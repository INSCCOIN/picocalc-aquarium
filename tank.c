/*
 * tank.c - the aquarium: background (water, surface, sand), the water
 * current, the bubbler and its bubbles; it runs the fish (fish.c) and the
 * plants (plants.c) too. See tank.h.
 *
 * The world is WORLD_W pixels wide and as tall as the screen; view_x is the
 * world x of the screen's left edge. A moving thing marks the screen tiles
 * under its old and new boxes dirty (mark_world), and tank_compose() draws
 * whatever lies inside the canvas it is handed.
 *
 * All arithmetic is integer. Positions of moving things are in 1/256 pixel.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "decor.h"
#include "dwellers.h"
#include "jellies.h"
#include "fish.h"
#include "fixmath.h"
#include "plants.h"
#include "render.h"
#include "settings.h"
#include "sound.h"
#include "tank.h"

typedef struct {
    int32_t x, y;       /* world position, 1/256 pixel                  */
    int16_t vy;         /* rise speed, 1/256 pixel per tick             */
    uint8_t r;          /* radius in pixels                             */
    uint8_t ph;         /* wobble phase                                 */
    uint8_t live;
} Bubble;

static Bubble   bubbles[BUBBLES_MAX];
static int      bubble_count;           /* bubbles in the water now        */
static int      view_x = VIEW_START_X;

/* the settings as the tank last applied them (-1: not applied yet) */
static int      stone_count = -1;
static int      stone_detail = -1;
static int      bubble_target;          /* wanted in the water at a time   */
static int      bubble_detail = -1;
static int      current_scale;          /* 256 is the tuned current        */
static int      spawn_acc;              /* 1/256 of a bubble owed          */
static int      next_stone;             /* the stone that blows next       */
static uint32_t tick_count;
static uint32_t rng_state = 1;

static uint16_t water_row[VIEW_H];      /* water colour of each screen row  */
static uint8_t  sand_off[WORLD_W];      /* sand top, rows below SAND_MIN_Y  */

/* ===================================================================== */
/*  Small helpers                                                         */
/* ===================================================================== */
static uint32_t rnd(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static int sand_top(int wx)
{
    return SAND_MIN_Y + sand_off[wx];
}

/* sideways push of the water at a world point, 1/256 pixel per tick */
static int current_at(int wx, int wy)
{
    int p1 = (int)(tick_count / CUR_TIME_DIV1) + wx / CUR_X_DIV1;
    int p2 = (int)(tick_count / CUR_TIME_DIV2) + wx / CUR_X_DIV2 - wy / CUR_Y_DIV2;

    int c = (sin_q8(p1) * CUR_AMP1 + sin_q8(p2) * CUR_AMP2) >> 8;

    return (c * current_scale) >> 8;
}

int tank_current_at(int wx, int wy)
{
    return current_at(wx, wy);
}

int tank_sand_top(int wx)
{
    return sand_top(wx);
}

/* mark a world box (inclusive corners) for redrawing */
static void mark_world(int x0, int y0, int x1, int y1)
{
    rd_dirty_rect(x0 - view_x, y0, x1 - x0 + 1, y1 - y0 + 1);
}

static void mark_bubble(const Bubble *b)
{
    int bx = (int)(b->x >> 8);
    int by = (int)(b->y >> 8);
    int r1 = b->r + 1;

    mark_world(bx - r1, by - r1, bx + r1, by + r1);
}

static int stone_y(int i)               /* centre of air stone i           */
{
    return sand_top(STONE_X[i]) - STONE_LIFT;
}

static void mark_stone(int i)
{
    mark_world(STONE_X[i] - STONE_RX, stone_y(i) - STONE_RY,
               STONE_X[i] + STONE_RX, stone_y(i) + STONE_RY);
}

/* ===================================================================== */
/*  Set up                                                                */
/* ===================================================================== */
static int lerp_channel(int a, int b, int t)    /* t is 0..255 */
{
    return a + (b - a) * t / 255;
}

void tank_init(uint32_t seed)
{
    tank_reseed(seed);

    for (int y = 0; y < VIEW_H; y++) {
        if (y < SURFACE_Y) {
            water_row[y] = AIR_COL;
        } else if (y == SURFACE_Y) {
            water_row[y] = SURFACE_COL;
        } else if (y <= SURFACE_Y + SURFACE_SHADE_ROWS) {
            water_row[y] = SURFACE_SHADE;
        } else {
            int t = (y - SURFACE_Y) * 255 / (VIEW_H - 1 - SURFACE_Y);
            water_row[y] = PIX(lerp_channel(WATER_TOP_R, WATER_BOT_R, t),
                               lerp_channel(WATER_TOP_G, WATER_BOT_G, t),
                               lerp_channel(WATER_TOP_B, WATER_BOT_B, t));
        }
    }

    for (int x = 0; x < WORLD_W; x++) {
        int swell  = sin_q8(x * SAND_P1_NUM / SAND_P1_DEN) * SAND_A1;
        int ripple = sin_q8(x * SAND_P2_NUM / SAND_P2_DEN) * SAND_A2;
        int off = (swell + ripple) >> 8;                /* -(A1+A2)..A1+A2 */
        sand_off[x] = (uint8_t)(off + SAND_A1 + SAND_A2);
    }

    tank_apply_settings();
}

void tank_reseed(uint32_t seed)
{
    rng_state = seed ? seed : 1;
    fish_reseed(seed);
    dwellers_reseed(seed);
    jellies_reseed(seed);
}

/* ===================================================================== */
/*  Settings the user can change                                          */
/* ===================================================================== */
/* Take the user's settings into the tank. Whatever looks different is marked
 * for redrawing; bubbles already rising just carry on (a lower bubble count
 * only slows the new ones). */
void tank_apply_settings(void)
{
    int sc = settings_count(ROW_STONES);
    int sd = settings_detail(ROW_STONES);
    int bd = settings_detail(ROW_BUBBLES);
    int cs = settings_count(ROW_CURRENT);

    if (sc != stone_count || sd != stone_detail) {
        for (int i = 0; i < STONES_MAX; i++)
            mark_stone(i);
        stone_count = sc;
        stone_detail = sd;
        if (next_stone >= stone_count)
            next_stone = 0;
    }
    if (bd != bubble_detail) {
        bubble_detail = bd;
        for (int i = 0; i < BUBBLES_MAX; i++)
            if (bubbles[i].live)
                mark_bubble(&bubbles[i]);
    }
    bubble_target = settings_count(ROW_BUBBLES);
    current_scale = CURRENT_SCALE[clamp(cs, 0, CURRENT_LEVELS - 1)];
    fish_apply_settings(view_x);
    plants_apply_settings(view_x);
    decor_apply_settings(view_x);
    dwellers_apply_settings(view_x);
    jellies_apply_settings(view_x);
}

int tank_bubble_count(void)
{
    return bubble_count;
}

/* ===================================================================== */
/*  One tick of the world                                                 */
/* ===================================================================== */
/* start one bubble at the next air stone in turn */
static void spawn_bubble(void)
{
    int stone = next_stone;

    next_stone = (next_stone + 1) % stone_count;

    for (int i = 0; i < BUBBLES_MAX; i++) {
        Bubble *b = &bubbles[i];
        if (b->live)
            continue;

        int r = BUBBLE_R_TABLE[rnd() & (BUBBLE_R_COUNT - 1)];
        int x = STONE_X[stone] + (int)(rnd() % (2 * BUBBLER_JITTER + 1)) - BUBBLER_JITTER;
        int y = stone_y(stone) - STONE_RY - 1;

        b->x = (int32_t)x * 256;
        b->y = (int32_t)y * 256;
        b->r = (uint8_t)r;
        b->vy = (int16_t)(BUBBLE_VY_BASE + BUBBLE_VY_PER_R * r);
        b->ph = (uint8_t)rnd();
        b->live = 1;
        bubble_count++;
        mark_bubble(b);
        sound_event(SOUND_BLOOP, r);
        return;
    }
}

static void move_bubble(Bubble *b)
{
    int bx = (int)(b->x >> 8);
    int by = (int)(b->y >> 8);

    mark_bubble(b);

    b->x += current_at(bx, by) + (sin_q8(b->ph) >> BUBBLE_WOB_SHIFT);
    b->ph = (uint8_t)(b->ph + BUBBLE_WOB_PH_STEP);
    b->y -= b->vy;

    bx = (int)(b->x >> 8);
    by = (int)(b->y >> 8);
    if (by < SURFACE_Y + b->r) {
        b->live = 0;                    /* popped at the surface         */
        bubble_count--;
        sound_event(SOUND_PIP, b->r);
        return;
    }
    if (bx < b->r + 1 || bx >= WORLD_W - b->r - 1) {
        b->live = 0;                    /* drifted out of the tank       */
        bubble_count--;
        return;
    }
    mark_bubble(b);
}

void tank_update(int pan_dir)
{
    tick_count++;

    if (pan_dir != 0) {
        int nx = clamp(view_x + pan_dir * PAN_PX_PER_TICK, 0, WORLD_W - VIEW_W);
        if (nx != view_x) {
            view_x = nx;
            rd_dirty_all();
        }
    }

    sound_set_current(clamp(iabs(current_at(WORLD_W / 2, SWISH_PROBE_Y)) *
                            CURRENT_LEVEL_SCALE, 0, 255));
    fish_update(view_x, tick_count);
    plants_update(view_x, tick_count);
    dwellers_update(view_x);
    jellies_update(view_x);

    for (int i = 0; i < BUBBLES_MAX; i++)
        if (bubbles[i].live)
            move_bubble(&bubbles[i]);

    /* A bubble lives about BUBBLE_LIFE_TICKS, so starting count / life of
     * them each tick keeps about count of them in the water. */
    if (stone_count > 0) {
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
    return SAND_COLS[(h >> 8) & (SAND_COL_COUNT - 1)];
}

static void draw_background(Canvas *c)
{
    for (int y = c->y; y < c->y + c->h; y++) {
        uint16_t water = water_row[y];

        if (y < SAND_MIN_Y) {
            cv_hline(c, c->x, y, c->w, water);
            continue;
        }
        uint16_t *row = c->px + (y - c->y) * c->w;
        for (int i = 0; i < c->w; i++) {
            int wx = view_x + c->x + i;
            row[i] = (y >= sand_top(wx)) ? sand_colour(wx, y) : water;
        }
    }
}

/* detail 1 is a plain oval, detail 2 adds a highlight and a shaded underside */
static void draw_stones(Canvas *c)
{
    for (int i = 0; i < stone_count; i++) {
        int cx = STONE_X[i] - view_x;
        int cy = stone_y(i);

        if (!cv_overlaps(c, cx - STONE_RX, cy - STONE_RY, cx + STONE_RX,
                         cy + STONE_RY))
            continue;
        cv_ellipse(c, cx, cy, STONE_RX, STONE_RY, COL_STONE);
        if (stone_detail >= 2) {
            cv_hline(c, cx - STONE_RX / 2, cy - STONE_RY + 1, STONE_RX,
                     COL_STONE_HI);
            cv_hline(c, cx - STONE_RX / 2, cy + STONE_RY - 1, STONE_RX,
                     COL_STONE_LO);
        }
    }
}

static void draw_bubble(Canvas *c, const Bubble *b)
{
    int cx = (int)(b->x >> 8) - view_x;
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

void tank_compose(Canvas *c)
{
    draw_background(c);
    plants_compose(c, view_x, LAYER_BACK);
    decor_compose(c, view_x);
    draw_stones(c);
    dwellers_compose(c, view_x);
    jellies_compose(c, view_x);
    fish_compose(c, view_x);
    for (int i = 0; i < BUBBLES_MAX; i++)
        if (bubbles[i].live)
            draw_bubble(c, &bubbles[i]);
    plants_compose(c, view_x, LAYER_FRONT);
}
