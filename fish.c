/*
 * fish.c - the fish (see fish.h). Portable C, integer only.
 *
 * A fish has a position and a speed in 1/256 pixel, a facing (+1 right, -1
 * left) and a plan: a speed to swim at and a depth to head for, renewed every
 * few seconds. Angelfish and goldfish just follow their own plans. The tetras
 * follow a leader that nobody sees: it follows a plan like any fish, and each
 * tetra heads for its own place round it, which drifts a little, so the school
 * stays loose and ragged. The rasboras are a second school, with a leader of
 * their own, so the two schools swim apart. The corydoras catfish swim low and
 * now and then stop (a plan with a speed under FISH_PAUSE_BELOW is a stop).
 *
 * A turn takes FISH_TURN_TICKS: the fish thins to nothing, comes out facing the
 * other way and widens again. Seen from the side that is what a fish does.
 *
 * Drawing is by columns: a fish is a stack of one pixel wide upright strips,
 * counted from its nose back, so the same code draws it facing either way and
 * a turn only has to squeeze the columns together.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "fish.h"
#include "fixmath.h"
#include "render.h"
#include "settings.h"
#include "sprite.h"

typedef struct {
    int32_t  x, y;          /* world position of the centre, 1/256 pixel    */
    int16_t  vx, vy;        /* speed, 1/256 pixel per tick                  */
    int16_t  tspeed;        /* the speed it means to swim at                */
    int16_t  ty;            /* the depth (pixels) it is heading for         */
    uint16_t timer;         /* ticks until its next plan                    */
    int16_t  kx, ky;        /* where it was last drawn, whole pixels        */
    uint8_t  kframe;        /* tail pose it was last drawn with             */
    uint8_t  kturn;         /* it was last drawn in the middle of a turn    */
    uint8_t  tail;          /* tail phase, 256 a cycle                      */
    uint8_t  turn;          /* ticks of the turn still to go, 0: not turning */
    int8_t   f;             /* facing: +1 right, -1 left                    */
    uint8_t  live;
} Fish;

typedef struct {            /* where and how a fish is being drawn          */
    int cx, cy;             /* screen position of the centre                */
    int f;                  /* facing                                       */
    int s;                  /* width, 256 is full (less during a turn)      */
} Pose;

static Fish     fishes[FISH_MAX];
static Fish     lead[SPECIES_COUNT];        /* each school's leader        */
static int      lead_live[SPECIES_COUNT];
static int      details[SPECIES_COUNT] = { -1, -1, -1, -1, -1 };
static uint32_t rng_state = 1;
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

void fish_reseed(uint32_t seed)
{
    rng_state = seed ? seed : 1;
}

/* half width and half height of the box a fish is redrawn in */
static void extent(int sp, int *hx, int *hy)
{
    const SpeciesDef *d = &SPECIES[sp];
    int fin = d->fin_top > d->fin_bottom ? d->fin_top : d->fin_bottom;
    int tall = d->ry + fin;
    int tail = d->tail_half + FISH_WAG_MAX;

    *hx = d->rx + d->tail_len + FISH_MARGIN;
    *hy = (tall > tail ? tall : tail) + FISH_MARGIN;
}

static void mark_fish(int sp, int xi, int yi, int view_x)
{
    int hx, hy;

    extent(sp, &hx, &hy);
    rd_dirty_rect(xi - hx - view_x, yi - hy, 2 * hx + 1, 2 * hy + 1);
}

static int frame_of(const Fish *p, int sp)
{
    return details[sp] >= 2 ? (p->tail >> 6) & 3 : 0;
}

/* width while turning: 256 when not, down to 0 half way through */
static int squash_of(const Fish *p)
{
    return 256 * iabs(2 * p->turn - FISH_TURN_TICKS) / FISH_TURN_TICKS;
}

/* ===================================================================== */
/*  Swimming                                                              */
/* ===================================================================== */
static void start_turn(Fish *p)
{
    if (p->turn == 0)
        p->turn = FISH_TURN_TICKS;
}

static void turn_step(Fish *p)
{
    p->turn--;
    if (p->turn == FISH_TURN_TICKS / 2)
        p->f = (int8_t)-p->f;               /* thin as a line: swap sides */
}

/* a new plan: a speed, a depth not far from the present one, a time */
static void new_plan(Fish *p, const SpeciesDef *d)
{
    int yi = (int)(p->y >> 8);

    p->tspeed = (int16_t)rnd_range(d->speed_min, d->speed_max);
    if (p->tspeed < FISH_PAUSE_BELOW && d->speed_min < FISH_PAUSE_BELOW)
        p->tspeed = 0;                      /* a stop, for those that make them */
    p->ty = (int16_t)clamp(yi + rnd_range(-FISH_DEPTH_RANGE, FISH_DEPTH_RANGE),
                           d->y_min, d->y_max);
    p->timer = (uint16_t)rnd_range(FISH_TIMER_MIN, FISH_TIMER_MAX);
    if (rnd() % FISH_BURST_ODDS == 0) {     /* now and then, a burst of speed */
        p->tspeed = (int16_t)(d->speed_max * FISH_BURST_PCT / 100);
        p->timer = (uint16_t)rnd_range(FISH_BURST_MIN, FISH_BURST_MAX);
    }
    if (rnd() % FISH_REVERSE_ODDS == 0)
        start_turn(p);
}

/* a fish on its own: plans, turns at the ends, speed towards its plan */
static void steer_alone(Fish *p, int sp)
{
    const SpeciesDef *d = &SPECIES[sp];
    int xi = (int)(p->x >> 8);
    int tv;

    if (p->turn) {
        turn_step(p);
    } else {
        if (p->timer > 0)
            p->timer--;
        if (p->timer == 0)
            new_plan(p, d);
        int edge = FISH_EDGE + (iabs(p->vx) >> FISH_EDGE_SPEED_SHIFT);

        if ((p->f > 0 && xi > WORLD_W - edge) || (p->f < 0 && xi < edge))
            start_turn(p);
    }

    if (p->turn > FISH_TURN_TICKS / 2)
        tv = 0;                             /* still to turn: slow down   */
    else if (p->turn)
        tv = p->f * (d->speed_min / 2);     /* turned: start off again    */
    else
        tv = p->f * p->tspeed;
    p->vx = (int16_t)(p->vx + clamp(tv - p->vx, -FISH_ACC, FISH_ACC));
}

/* the place slot has in its school, relative to the leader */
static void school_offset(int sp, int slot, int *ox, int *oy)
{
    if (sp == SP_TETRA) {
        *ox = TETRA_OFF[slot][0];
        *oy = TETRA_OFF[slot][1];
    } else {
        *ox = RASBORA_OFF[slot][0];
        *oy = RASBORA_OFF[slot][1];
    }
}

/* a school fish: head for its place round the leader */
static void steer_school(Fish *p, int sp, int slot, uint32_t tick)
{
    const SpeciesDef *d = &SPECIES[sp];
    const Fish *ld = &lead[sp];
    int ox, oy, dx;

    school_offset(sp, slot, &ox, &oy);
    ox += (sin_q8((int)(tick >> 3) + slot * 41) * FISH_SWIM_X) >> 8;
    oy += (sin_q8((int)(tick >> 4) + slot * 23) * FISH_SWIM_Y) >> 8;
    dx = (int)(ld->x >> 8) + ox - (int)(p->x >> 8);
    int want;

    p->ty = (int16_t)clamp((int)(ld->y >> 8) + oy, d->y_min, d->y_max);
    want = ld->vx + clamp(dx * FISH_PULL, -FISH_PULL_MAX, FISH_PULL_MAX);
    want = clamp(want, -FISH_VMAX, FISH_VMAX);

    if (p->turn)
        turn_step(p);
    else if (iabs(p->vx) > FISH_FLIP_MIN && ((p->vx > 0) != (p->f > 0)))
        start_turn(p);
    p->vx = (int16_t)(p->vx + clamp(want - p->vx, -FISH_ACC, FISH_ACC));
}

/* depth: ease towards the planned depth, then move and flap the tail */
static void advance(Fish *p, const SpeciesDef *d)
{
    int32_t want = clamp((int)((((int32_t)p->ty << 8) - p->y) >> 5),
                         -FISH_VY_MAX, FISH_VY_MAX);

    p->vy = (int16_t)(p->vy + clamp((int)want - p->vy, -FISH_VACC, FISH_VACC));
    p->x += p->vx;
    p->y += p->vy;
    p->x = clamp((int)(p->x >> 8), FISH_EDGE_HARD, WORLD_W - FISH_EDGE_HARD) * 256 +
           (int32_t)(p->x & 255);
    p->y = (int32_t)clamp((int)(p->y >> 8), d->y_min, d->y_max) * 256 +
           (int32_t)(p->y & 255);
    p->tail = (uint8_t)(p->tail + FISH_TAIL_BASE + (iabs(p->vx) >> FISH_TAIL_SHIFT));
}

/* ===================================================================== */
/*  Coming and going                                                      */
/* ===================================================================== */
/* a fish at a random place, swimming at a random speed in a random direction */
static void place_anywhere(Fish *p, int sp)
{
    const SpeciesDef *d = &SPECIES[sp];

    p->x = (int32_t)rnd_range(2 * FISH_EDGE, WORLD_W - 2 * FISH_EDGE) * 256;
    p->y = (int32_t)rnd_range(d->y_min, d->y_max) * 256;
    p->f = (rnd() & 1) ? 1 : -1;
    p->tspeed = (int16_t)rnd_range(d->speed_min, d->speed_max);
    p->vx = (int16_t)(p->f * p->tspeed);
}

static void spawn(Fish *p, int sp, int slot, int view_x)
{
    const SpeciesDef *d = &SPECIES[sp];

    if (d->school) {                        /* start inside the school     */
        const Fish *ld = &lead[sp];
        int ox, oy, xi, yi;

        school_offset(sp, slot, &ox, &oy);
        xi = (int)(ld->x >> 8) + ox;
        yi = (int)(ld->y >> 8) + oy;

        p->x = (int32_t)clamp(xi, FISH_EDGE_HARD, WORLD_W - FISH_EDGE_HARD) * 256;
        p->y = (int32_t)clamp(yi, d->y_min, d->y_max) * 256;
        p->f = ld->f;
        p->tspeed = ld->tspeed;
        p->vx = ld->vx;
    } else {
        place_anywhere(p, sp);
    }
    p->vy = 0;
    p->ty = (int16_t)(p->y >> 8);
    p->timer = (uint16_t)rnd_range(FISH_TIMER_MIN, FISH_TIMER_MAX);
    p->turn = 0;
    p->tail = (uint8_t)rnd();
    p->live = 1;
    p->kx = (int16_t)(p->x >> 8);
    p->ky = (int16_t)(p->y >> 8);
    p->kframe = (uint8_t)frame_of(p, sp);
    p->kturn = 0;
    mark_fish(sp, p->kx, p->ky, view_x);
}

/* Take the user's settings: add or remove fish, redraw a kind whose detail
 * changed. */
void fish_apply_settings(int view_x)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        int n = settings_count(FISH_ROW[sp]);
        int det = settings_detail(FISH_ROW[sp]);

        if (SPECIES[sp].school && n > 0 && !lead_live[sp]) {
            Fish *ld = &lead[sp];

            place_anywhere(ld, sp);
            ld->vy = 0;
            ld->ty = (int16_t)(ld->y >> 8);
            ld->timer = (uint16_t)rnd_range(FISH_TIMER_MIN, FISH_TIMER_MAX);
            ld->turn = 0;
            lead_live[sp] = 1;
        }
        if (det != details[sp]) {
            for (int i = 0; i < FISH_SLOTS[sp]; i++) {
                Fish *p = &fishes[FISH_FIRST[sp] + i];
                if (p->live)
                    mark_fish(sp, p->kx, p->ky, view_x);
            }
            details[sp] = det;
            sprites_forget();
        }
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            Fish *p = &fishes[FISH_FIRST[sp] + i];

            if (i < n && !p->live) {
                spawn(p, sp, i, view_x);
            } else if (i >= n && p->live) {
                mark_fish(sp, p->kx, p->ky, view_x);
                p->live = 0;
            }
        }
    }
}

/* ===================================================================== */
/*  One tick                                                              */
/* ===================================================================== */
void fish_update(int view_x, uint32_t tick)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        if (lead_live[sp]) {
            steer_alone(&lead[sp], sp);
            advance(&lead[sp], &SPECIES[sp]);
            /* a leader is not drawn, so it needs no redrawing */
        }
    }

    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            Fish *p = &fishes[FISH_FIRST[sp] + i];
            int xi, yi, frame;

            if (!p->live)
                continue;
            if (SPECIES[sp].school)
                steer_school(p, sp, i, tick);
            else
                steer_alone(p, sp);
            advance(p, &SPECIES[sp]);

            xi = (int)(p->x >> 8);
            yi = (int)(p->y >> 8);
            frame = frame_of(p, sp);
            if (xi != p->kx || yi != p->ky || frame != p->kframe ||
                p->turn || p->kturn) {
                mark_fish(sp, p->kx, p->ky, view_x);    /* where it was */
                mark_fish(sp, xi, yi, view_x);          /* where it is  */
                p->kx = (int16_t)xi;
                p->ky = (int16_t)yi;
                p->kframe = (uint8_t)frame;
                p->kturn = p->turn != 0;
            }
        }
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
/* An upright strip of the fish: u counts from the centre towards the nose,
 * v from the centre line down. v0 <= v <= v1. */
static void strip(Canvas *c, const Pose *ps, int u, int v0, int v1, uint16_t col)
{
    if (v1 < v0)
        return;
    cv_vline(c, ps->cx + ps->f * (u * ps->s / 256), ps->cy + v0, v1 - v0 + 1, col);
}

/* half height of the body at column u: an ellipse, rounded to the nearest */
static int body_h(const SpeciesDef *d, int u)
{
    int rx2 = d->rx * d->rx;
    int h2 = d->ry * d->ry * (rx2 - u * u) / rx2;
    int h = 0;

    while ((2 * h + 1) * (2 * h + 1) <= 4 * h2)
        h++;
    return h;
}

/* A fin along the top (sign -1) or the bottom (sign +1) of the body. A
 * swept fin is tallest at the back, otherwise at the front. */
static void draw_fin(Canvas *c, const Pose *ps, const SpeciesDef *d, int sign,
                     int height, uint16_t col)
{
    int u0 = -(d->rx - 1);
    int u1 = d->rx / 2;
    int span = u1 - u0;

    if (height == 0)
        return;
    for (int u = u0; u <= u1; u++) {
        int n = d->fin_swept ? (u1 - u) : (u - u0);
        int fh = 1 + height * n / span;
        int h = body_h(d, u);

        if (sign < 0)
            strip(c, ps, u, -h - fh, -h, col);
        else
            strip(c, ps, u, h, h + fh, col);
    }
}

/* the fish of one kind and look, with the tail in one of its four poses, drawn
 * as shapes (look is a slot number; it picks the look as slot does) */
static void draw_fish_shape(Canvas *c, const Pose *pp, int sp, int look,
                            int wag_i)
{
    const SpeciesDef *d = &SPECIES[sp];
    const FishLook *lk = &FISH_LOOK[sp][look % FISH_LOOK_N[sp]];
    int det = details[sp];
    Pose ps = *pp;

    /* tail: a triangle that widens away from the body, its tip swinging */
    int wag = det >= 2 ? FISH_WAG[wag_i] : 0;
    for (int k = 0; k < d->tail_len; k++) {
        int half = d->tail_half * (k + 1) / d->tail_len;
        int shift = wag * (k + 1) / d->tail_len;

        if (half < 1)
            half = 1;
        strip(c, &ps, -(d->rx - 1) - k, shift - half, shift + half, lk->fin);
    }

    if (det >= 2) {
        draw_fin(c, &ps, d, -1, d->fin_top, lk->fin);
        draw_fin(c, &ps, d, 1, d->fin_bottom, lk->fin);
    }

    /* body: with a lighter belly at detail 3 */
    for (int u = -d->rx; u <= d->rx; u++) {
        int h = body_h(d, u);

        if (det >= 3) {
            int nb = h / 3 > 1 ? h / 3 : 1;

            strip(c, &ps, u, -h, h - nb, lk->body);
            strip(c, &ps, u, h - nb + 1, h, lk->belly);
        } else {
            strip(c, &ps, u, -h, h, lk->body);
        }
    }

    /* markings */
    if (det >= 3) {
        if (lk->stripe == STRIPE_TETRA) {
            for (int u = -(d->rx - 2); u <= d->rx - 3; u++)
                strip(c, &ps, u, -1, -1, lk->mark);
            for (int u = -(d->rx - 1); u <= 0; u++)
                strip(c, &ps, u, 1, body_h(d, u), lk->mark2);
        } else if (lk->stripe == STRIPE_ANGEL) {
            for (int u = 1; u <= 2; u++)
                strip(c, &ps, u, -body_h(d, u), body_h(d, u), lk->mark);
            for (int u = -3; u <= -2; u++)
                strip(c, &ps, u, -body_h(d, u), body_h(d, u), lk->mark);
        } else if (lk->stripe == STRIPE_RASBORA) {
            for (int u = -(d->rx - 1); u <= d->rx - 3; u++)
                strip(c, &ps, u, 0, 1, lk->mark);
        } else if (lk->stripe == STRIPE_CORY_LINES) {
            for (int u = -(d->rx - 3); u <= d->rx - 3; u++) {
                strip(c, &ps, u, -2, -2, lk->mark);
                strip(c, &ps, u, 1, 1, lk->mark);
            }
            strip(c, &ps, d->rx + 1, 1, 1, lk->mark);   /* the barbels  */
            strip(c, &ps, d->rx + 2, 2, 2, lk->mark);
            strip(c, &ps, d->rx + 1, 2, 2, lk->mark);
        } else if (lk->stripe == STRIPE_CORY) {
            for (int k = 0; k < FISH_CORY_SPOTS; k++)
                strip(c, &ps, FISH_CORY_SPOT[k][0], FISH_CORY_SPOT[k][1],
                      FISH_CORY_SPOT[k][1], lk->mark);
            strip(c, &ps, d->rx + 1, 1, 1, lk->mark);    /* the barbels  */
            strip(c, &ps, d->rx + 2, 2, 2, lk->mark);
            strip(c, &ps, d->rx + 1, 2, 2, lk->mark);
        } else if (lk->stripe == STRIPE_GOLD) {
            for (int u = -4; u <= 3; u++)
                strip(c, &ps, u, -body_h(d, u) + 1, -body_h(d, u) + 1, lk->mark);
        }
    }

    /* eye */
    if (det >= 2) {
        int ue = d->rx - d->eye_back;
        int ve = -(int)d->eye_up;

        strip(c, &ps, ue, ve, ve + d->eye_size - 1, COL_FISH_EYE);
        if (d->eye_size >= 2) {
            strip(c, &ps, ue - 1, ve, ve + d->eye_size - 1, COL_FISH_EYE);
            if (det >= 3)
                strip(c, &ps, ue + 1, ve, ve, COL_FISH_EYE_WHITE);
        }
    }
}

/* Sprites: one per kind, look and tail pose, baked when first needed and
 * forgotten when a detail level changes */
typedef struct { int sp, look, wag_i; } FishBake;

static uint8_t     sprite_buf[SPRITE_FISH_BYTES];
static SpriteStore sprites = { sprite_buf, SPRITE_FISH_BYTES, 0 };
static uint16_t    sprite_off[SPECIES_COUNT][FISH_LOOKS_MAX][4];

static void sprites_forget(void)
{
    sprite_store_clear(&sprites);
    memset(sprite_off, 0, sizeof sprite_off);
}

static void bake_fish(Canvas *c, int cx, int cy, const void *arg)
{
    const FishBake *b = arg;
    Pose ps;

    ps.cx = cx;
    ps.cy = cy;
    ps.f = 1;
    ps.s = 256;
    draw_fish_shape(c, &ps, b->sp, b->look, b->wag_i);
}

static void draw_fish(Canvas *c, const Fish *p, int sp, int slot, int view_x)
{
    int hx, hy;
    int look = slot % FISH_LOOK_N[sp];
    int wag_i = details[sp] >= 2 ? (p->tail >> 6) & 3 : 0;
    Pose ps;

    ps.cx = (int)(p->x >> 8) - view_x;
    ps.cy = (int)(p->y >> 8);
    ps.f = p->f;
    ps.s = squash_of(p);
    extent(sp, &hx, &hy);
    if (!cv_overlaps(c, ps.cx - hx, ps.cy - hy, ps.cx + hx, ps.cy + hy))
        return;

    if (settings_count(ROW_ART) == ART_SPRITES) {
        uint16_t *off = &sprite_off[sp][look][wag_i];

        if (*off == SPRITE_NOT_BAKED) {
            FishBake b = { sp, look, wag_i };

            *off = sprite_bake(&sprites, hx, hx, hy, hy, bake_fish, &b);
        }
        if (*off != SPRITE_FAILED) {
            sprite_draw(c, &sprites, *off, ps.cx, ps.cy, ps.f, ps.s);
            return;
        }
    }
    draw_fish_shape(c, &ps, sp, look, wag_i);
}

void fish_compose(Canvas *c, int view_x)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++)
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            const Fish *p = &fishes[FISH_FIRST[sp] + i];

            if (p->live)
                draw_fish(c, p, sp, i, view_x);
        }
}
