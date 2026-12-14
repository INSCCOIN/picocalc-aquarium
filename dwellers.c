/*
 * dwellers.c - snails and shrimp (see dwellers.h). Portable C, integer only.
 *
 * A dweller has an x in 1/256 pixel, a speed, a facing (+1 right, -1 left) and
 * a plan that lasts a few seconds: a snail creeps or rests; a shrimp walks,
 * rests or darts (a fast hop that lifts it off the sand and sets it down
 * again). Its feet are always on the sand under it, which the tank gives. A
 * dweller marks its old and new boxes for redrawing only when its whole pixel
 * position, its leg pose or its facing changed.
 *
 * Drawing is by rows and columns relative to the foot, with the head toward
 * +u and the facing turning that into left or right, so one routine draws
 * either way round.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "dwellers.h"
#include "fixmath.h"
#include "render.h"
#include "settings.h"
#include "sprite.h"
#include "tank.h"
#include "food.h"
#include "life.h"
#include "world.h"

enum { MODE_WALK, MODE_REST, MODE_DART };

typedef struct {
    int32_t  x;             /* world x of the foot, 1/256 pixel             */
    int16_t  vx;            /* speed, 1/256 pixel per tick                  */
    uint16_t timer;         /* ticks until the next plan                    */
    uint8_t  mode;
    uint8_t  dart, dart_len;    /* ticks of the dart gone, and in all       */
    uint8_t  phase;         /* leg timing, counts while it moves            */
    int8_t   f;             /* facing: +1 right, -1 left                    */
    uint8_t  live;
    int16_t  kx, ky;        /* foot where it was last drawn, whole pixels   */
    uint8_t  kframe;        /* leg pose it was last drawn with              */
    int8_t   kf;            /* facing it was last drawn with                */
    uint8_t  hop;           /* height off the sand now, pixels              */
} Dweller;

static Dweller  dwellers[DWELLERS_MAX];
static int      details[DWELLER_KINDS] = { -1, -1 };
static uint32_t rng_state = 7;
static void sprites_forget(void);           /* defined with the sprite drawing */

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

static int rnd_range(int lo, int hi)
{
    return hi <= lo ? lo : lo + (int)(rnd() % (uint32_t)(hi - lo + 1));
}

void dwellers_reseed(uint32_t seed)
{
    rng_state = seed ? seed * DWELLER_SEED_MUL | 1u : 7;
}

static void box_of(int kind, int *hx, int *h)
{
    *hx = kind == DW_SNAIL ? SNAIL_BOX_HX : SHRIMP_BOX_HX;
    *h = kind == DW_SNAIL ? SNAIL_BOX_H : SHRIMP_BOX_H;
}

/* where the foot is: on the sand under x, lifted by a hop */
static int foot_y(const Dweller *d)
{
    int xi = clamp((int)(d->x >> 8), 0, WORLD_W - 1);

    return tank_sand_top(xi) + 1 - d->hop;
}

static int frame_of(const Dweller *d, int kind)
{
    if (kind != DW_SHRIMP || details[kind] < 2 || d->vx == 0)
        return 0;
    return (d->phase / SHRIMP_FRAME_TICKS) & 1;
}

static void mark_box(int kind, int xi, int yi)
{
    int hx, h;

    box_of(kind, &hx, &h);
    rd_dirty_world(xi - hx, yi - h, 2 * hx + 1, h + 3);
}

/* ===================================================================== */
/*  Plans                                                                 */
/* ===================================================================== */
static void plan_snail(Dweller *d)
{
    if (rnd() % SNAIL_TURN_ODDS == 0)
        d->f = (int8_t)-d->f;
    d->timer = (uint16_t)rnd_range(SNAIL_PLAN_MIN, SNAIL_PLAN_MAX);
    if ((int)(rnd() % 100u) < SNAIL_REST_PERCENT)
        d->vx = 0;
    else
        d->vx = (int16_t)(d->f * rnd_range(SNAIL_SPEED_MIN, SNAIL_SPEED_MAX));
}

static void plan_shrimp(Dweller *d)
{
    int roll = (int)(rnd() % 100u);

    if (rnd() % SHRIMP_TURN_ODDS == 0)
        d->f = (int8_t)-d->f;
    d->timer = (uint16_t)rnd_range(SHRIMP_PLAN_MIN, SHRIMP_PLAN_MAX);
    if (roll < SHRIMP_WALK_PERCENT) {
        d->mode = MODE_WALK;
        d->vx = (int16_t)(d->f * rnd_range(SHRIMP_WALK_MIN, SHRIMP_WALK_MAX));
    } else if (roll < SHRIMP_WALK_PERCENT + SHRIMP_REST_PERCENT) {
        d->mode = MODE_REST;
        d->vx = 0;
    } else {
        d->mode = MODE_DART;
        d->dart = 0;
        d->dart_len = (uint8_t)rnd_range(SHRIMP_DART_MIN, SHRIMP_DART_MAX);
        d->vx = (int16_t)(d->f * SHRIMP_DART_SPEED);
        d->timer = (uint16_t)(d->dart_len + rnd_range(SHRIMP_AFTER_MIN,
                                                      SHRIMP_AFTER_MAX));
    }
}

/* ===================================================================== */
/*  Settings                                                              */
/* ===================================================================== */
static void spawn(Dweller *d, int kind)
{
    d->x = (int32_t)rnd_range(0, WORLD_W - 1) * 256;
    d->f = (rnd() & 1) ? 1 : -1;
    d->vx = 0;
    d->mode = MODE_REST;
    d->dart = d->dart_len = 0;
    d->phase = (uint8_t)rnd();
    d->hop = 0;
    d->timer = (uint16_t)rnd_range(1, 60);
    d->live = 1;
    d->kx = (int16_t)(d->x >> 8);
    d->ky = (int16_t)foot_y(d);
    d->kframe = 0;
    d->kf = d->f;
    mark_box(kind, d->kx, d->ky);
}

void dwellers_apply_settings(void)
{
    for (int kind = 0; kind < DWELLER_KINDS; kind++) {
        int n = settings_count(DWELLER_ROW[kind]);
        int det = settings_detail(DWELLER_ROW[kind]);

        if (det != details[kind]) {
            for (int i = 0; i < DWELLER_SLOTS[kind]; i++) {
                const Dweller *d = &dwellers[DWELLER_FIRST[kind] + i];
                if (d->live)
                    mark_box(kind, d->kx, d->ky);
            }
            details[kind] = det;
            sprites_forget();
        }
        for (int i = 0; i < DWELLER_SLOTS[kind]; i++) {
            Dweller *d = &dwellers[DWELLER_FIRST[kind] + i];

            if (i < n && !d->live) {
                spawn(d, kind);
            } else if (i >= n && d->live) {
                mark_box(kind, d->kx, d->ky);
                d->live = 0;
            }
        }
    }
}

/* ===================================================================== */
/*  One tick                                                              */
/* ===================================================================== */
static void step(Dweller *d, int kind)
{
    int xi, yi, frame;

    if (d->timer > 0)
        d->timer--;
    if (d->timer == 0) {
        if (kind == DW_SNAIL)
            plan_snail(d);
        else
            plan_shrimp(d);
    }

    if (kind == DW_SHRIMP && d->mode == MODE_DART) {
        int t = d->dart, len = d->dart_len;

        if (t < len) {                      /* up and over: a parabola      */
            d->hop = (uint8_t)(4 * SHRIMP_HOP_H * t * (len - t) / (len * len));
            d->dart++;
        } else {                            /* landed: settle               */
            d->hop = 0;
            d->mode = MODE_REST;
            d->vx = 0;
        }
    }

    /* food on the sand nearby: crawl to it and eat it */
    if (d->mode != MODE_DART && (d->phase & 7) == 0) {
        int fx, fy, x0 = (int)(d->x >> 8);
        int i = food_nearest(x0, foot_y(d), FOOD_SEE_FLOOR, 1, &fx, &fy);

        if (i >= 0) {
            int dx = wrap_dx(x0, fx);

            if (iabs(dx) <= 2) {
                food_eat(i);
                d->vx = 0;
            } else {
                d->f = dx > 0 ? 1 : -1;
                d->vx = (int16_t)(d->f * CRAWL_SEEK_SPEED);
                d->mode = MODE_WALK;
                if (d->timer < 20)
                    d->timer = 20;
            }
        }
    }
    if (d->vx == 0 && (rnd() & 15) == 0)
        d->phase++;                         /* so it looks for food now and then */
    d->x = wrap_x256(d->x + d->vx);
    if (d->vx != 0)
        d->phase++;

    xi = (int)(d->x >> 8);
    yi = foot_y(d);
    frame = frame_of(d, kind);
    if (xi != d->kx || yi != d->ky || frame != d->kframe || d->f != d->kf) {
        mark_box(kind, d->kx, d->ky);       /* where it was          */
        mark_box(kind, xi, yi);             /* where it is           */
        d->kx = (int16_t)xi;
        d->ky = (int16_t)yi;
        d->kframe = (uint8_t)frame;
        d->kf = d->f;
    }
}

void dwellers_update(void)
{
    for (int kind = 0; kind < DWELLER_KINDS; kind++)
        for (int i = 0; i < DWELLER_SLOTS[kind]; i++) {
            Dweller *d = &dwellers[DWELLER_FIRST[kind] + i];

            if (d->live)
                step(d, kind);
        }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
/* a run of pixels from u0 to u1 (head toward +u) in one row v above the foot */
static void run(Canvas *c, int cx, int f, int fy, int u0, int u1, int v,
                uint16_t col)
{
    int xa = cx + f * u0, xb = cx + f * u1;

    cv_hline(c, xa < xb ? xa : xb, fy - v, iabs(u1 - u0) + 1, col);
}

static void dot(Canvas *c, int cx, int f, int fy, int u, int v, uint16_t col)
{
    cv_pixel(c, cx + f * u, fy - v, col);
}

static void draw_snail_at(Canvas *c, int cx, int fy, int f, int det)
{
    int su = SNAIL_SHELL_U;

    /* the foot: two rows, the head end a little higher at detail 2 and up */
    run(c, cx, f, fy, -SNAIL_FOOT_BACK, SNAIL_FOOT_FRONT, 0, SNAIL_BODY);
    run(c, cx, f, fy, -SNAIL_FOOT_BACK + 3, SNAIL_FOOT_FRONT, 1, SNAIL_BODY);
    if (det >= 2) {
        run(c, cx, f, fy, SNAIL_FOOT_FRONT - 2, SNAIL_FOOT_FRONT, 2, SNAIL_BODY);
        run(c, cx, f, fy, SNAIL_FOOT_FRONT - 1, SNAIL_FOOT_FRONT, 3, SNAIL_BODY);
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT, 4, SNAIL_BODY);         /* stalks */
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT, 5, SNAIL_BODY);
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT - 2, 4, SNAIL_BODY);
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT - 2, 5, SNAIL_BODY);
        run(c, cx, f, fy, -SNAIL_FOOT_BACK, SNAIL_FOOT_FRONT, 0, SNAIL_BODY_LO);
    }
    if (det >= 3) {
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT, 6, SNAIL_EYE);
        dot(c, cx, f, fy, SNAIL_FOOT_FRONT - 2, 6, SNAIL_EYE);
    }

    /* the shell: a dome on the back of the foot */
    for (int r = 0; r < SNAIL_SHELL_H; r++) {
        int w = dome_half(SNAIL_SHELL_RX, SNAIL_SHELL_H, r);
        uint16_t col = SNAIL_SHELL_PAL.col;

        if (det >= 2 && r >= SNAIL_SHELL_H - 2)
            col = SNAIL_SHELL_PAL.hi;
        else if (det >= 2 && r < 2)
            col = SNAIL_SHELL_PAL.lo;
        run(c, cx, f, fy, su - w, su + w, 2 + r, col);
    }
    if (det >= 3)
        for (int k = 0; k < SNAIL_SPIRAL_N; k++)
            dot(c, cx, f, fy, su + SNAIL_SPIRAL[k][0], 2 + SNAIL_SPIRAL[k][1],
                SNAIL_SHELL_PAL.lo);
}

static void draw_shrimp_at(Canvas *c, int cx, int fy, int f, int det,
                           int frame, int hop)
{
    /* legs first, so the body covers their tops */
    if (det >= 2)
        for (int k = 0; k < SHRIMP_LEGS; k++) {
            int u = SHRIMP_LEG_U[k] + (((k + frame) & 1) ? 1 : 0);

            dot(c, cx, f, fy, u, 0, SHRIMP_LO);
            dot(c, cx, f, fy, u, 1, SHRIMP_LO);
            if (hop == 0)
                dot(c, cx, f, fy, u + ((k & 1) ? -1 : 1), 0, SHRIMP_LO);
        }

    for (int k = 0; k < SHRIMP_PARTS; k++) {
        int u0 = SHRIMP_PART[k][0], u1 = SHRIMP_PART[k][1];
        int v0 = SHRIMP_PART[k][2], v1 = SHRIMP_PART[k][3];

        for (int v = v0; v <= v1; v++) {
            uint16_t col = SHRIMP_COL;

            if (det >= 3 && v == v1)
                col = SHRIMP_LO;                    /* a darker back        */
            else if (det >= 3 && v == v0)
                col = SHRIMP_HI;                    /* a lighter belly      */
            run(c, cx, f, fy, u0, u1, v, col);
        }
    }

    if (det >= 2) {
        dot(c, cx, f, fy, 8, 6, SHRIMP_EYE);        /* the eye              */
        for (int i = 0; i < SHRIMP_ANT_LEN; i++) {  /* two long antennae    */
            dot(c, cx, f, fy, 9 + i, 7 + i / 2, SHRIMP_LO);
            dot(c, cx, f, fy, 9 + i, 5 + i / 5, SHRIMP_LO);
        }
    } else {
        for (int i = 0; i < SHRIMP_ANT_LEN / 2; i++)
            dot(c, cx, f, fy, 9 + i, 7 + i / 2, SHRIMP_COL);
    }
    if (det >= 3) {
        dot(c, cx, f, fy, 10, 3, SHRIMP_COL);       /* a claw               */
        dot(c, cx, f, fy, 11, 3, SHRIMP_COL);
    }
}

/* Sprites: a snail is one picture; a shrimp has two leg poses, on the sand or
 * in a hop. Baked when first needed, forgotten when a detail level changes. */
typedef struct { int kind, det, variant; } DwellerBake;

static uint8_t     sprite_buf[SPRITE_DWELL_BYTES];
static SpriteStore sprites = { sprite_buf, SPRITE_DWELL_BYTES, 0 };
static uint16_t    sprite_off[DWELLER_KINDS][4];

static void sprites_forget(void)
{
    sprite_store_clear(&sprites);
    memset(sprite_off, 0, sizeof sprite_off);
}

static void bake_dweller(Canvas *c, int cx, int cy, const void *arg)
{
    const DwellerBake *b = arg;

    if (b->kind == DW_SNAIL)
        draw_snail_at(c, cx, cy, 1, b->det);
    else
        draw_shrimp_at(c, cx, cy, 1, b->det, b->variant & 1, b->variant >> 1);
}

static void draw_dweller(Canvas *c, const Dweller *d, int kind, int det,
                         int shift)
{
    int cx = (int)(d->x >> 8) + shift;
    int variant = kind == DW_SHRIMP ? frame_of(d, kind) + (d->hop ? 2 : 0) : 0;

    if (settings_count(ROW_ART) == ART_SPRITES) {
        uint16_t *off = &sprite_off[kind][variant];

        if (*off == SPRITE_NOT_BAKED) {
            DwellerBake b = { kind, det, variant };
            int hx, h;

            box_of(kind, &hx, &h);
            *off = sprite_bake(&sprites, hx, hx, h, 3, bake_dweller, &b);
        }
        if (*off != SPRITE_FAILED) {
            sprite_draw(c, &sprites, *off, cx, d->ky, d->f, 256);
            return;
        }
    }
    if (kind == DW_SNAIL)
        draw_snail_at(c, cx, d->ky, d->f, det);
    else
        draw_shrimp_at(c, cx, d->ky, d->f, det, variant & 1, variant >> 1);
}

/* ===================================================================== */
/*  Snail eggs (life mode) and a tap                                      */
/* ===================================================================== */
typedef struct { int16_t x, y; uint16_t secs; uint8_t live; } Egg;

static Egg      eggs[EGGS_MAX];
static uint16_t egg_secs;

static void mark_egg(const Egg *e)
{
    rd_dirty_world(e->x - 4, e->y - 4, 9, 6);
}

void dwellers_life_second(void)
{
    int snails = settings_count(ROW_SNAILS);

    for (int i = 0; i < EGGS_MAX; i++) {
        Egg *e = &eggs[i];

        if (!e->live || ++e->secs < SNAIL_HATCH_SECS)
            continue;
        e->live = 0;
        mark_egg(e);
        if (snails < SNAILS_MAX) {
            Dweller *d = &dwellers[DWELLER_FIRST[DW_SNAIL] + snails];

            settings_set_count(ROW_SNAILS, ++snails);
            spawn(d, DW_SNAIL);
            d->x = (int32_t)e->x << 8;
            d->kx = e->x;
            d->ky = (int16_t)foot_y(d);
            mark_box(DW_SNAIL, d->kx, d->ky);
            life_notice("SNAIL EGGS HATCHED!");
        }
    }
    if (snails == 0 || snails >= SNAILS_MAX || ++egg_secs < SNAIL_EGG_SECS)
        return;
    egg_secs = (uint16_t)rnd_range(0, SNAIL_EGG_SECS / 3);
    for (int i = 0; i < EGGS_MAX; i++) {
        Egg *e = &eggs[i];

        if (e->live)
            continue;
        const Dweller *d = &dwellers[DWELLER_FIRST[DW_SNAIL] + (int)(rnd() % (uint32_t)snails)];

        if (!d->live)
            return;
        e->x = (int16_t)wrap_x((int)(d->x >> 8) - d->f * 10);
        e->y = (int16_t)(tank_sand_top(e->x) + 1);
        e->secs = 0;
        e->live = 1;
        mark_egg(e);
        life_notice("A SNAIL LAID EGGS");
        return;
    }
}

static void eggs_compose(Canvas *c, int shift)
{
    static const int8_t DOT[5][2] = { {-2,0}, {0,0}, {2,0}, {-1,-2}, {1,-2} };

    for (int i = 0; i < EGGS_MAX; i++) {
        const Egg *e = &eggs[i];

        if (!e->live)
            continue;
        for (int k = 0; k < 5; k++)
            cv_ellipse(c, e->x + shift + DOT[k][0], e->y - 1 + DOT[k][1], 1, 1, COL_EGG);
    }
}

void dwellers_startle(int x, int y, int radius)
{
    (void)y;
    for (int kind = 0; kind < DWELLER_KINDS; kind++)
        for (int i = 0; i < DWELLER_SLOTS[kind]; i++) {
            Dweller *d = &dwellers[DWELLER_FIRST[kind] + i];
            int dx;

            if (!d->live)
                continue;
            dx = wrap_dx(x, (int)(d->x >> 8));
            if (iabs(dx) >= radius)
                continue;
            if (kind == DW_SNAIL) {
                d->vx = 0;                      /* into its shell: still  */
                d->timer = (uint16_t)rnd_range(90, 200);
            } else if (d->mode != MODE_DART) {
                d->f = dx >= 0 ? 1 : -1;        /* darts away             */
                d->mode = MODE_DART;
                d->dart = 0;
                d->dart_len = (uint8_t)rnd_range(SHRIMP_DART_MIN, SHRIMP_DART_MAX);
                d->vx = (int16_t)(d->f * SHRIMP_DART_SPEED);
                d->timer = (uint16_t)(d->dart_len + SHRIMP_AFTER_MIN);
            }
        }
}

void dwellers_compose(Canvas *c, int shift)
{
    eggs_compose(c, shift);
    for (int kind = 0; kind < DWELLER_KINDS; kind++) {
        int det = details[kind];

        for (int i = 0; i < DWELLER_SLOTS[kind]; i++) {
            const Dweller *d = &dwellers[DWELLER_FIRST[kind] + i];
            int hx, h;
            int cx = (int)(d->x >> 8) + shift;

            if (!d->live)
                continue;
            box_of(kind, &hx, &h);
            if (!cv_overlaps(c, cx - hx, d->ky - h, cx + hx, d->ky + 2))
                continue;
            draw_dweller(c, d, kind, det, shift);
        }
    }
}
