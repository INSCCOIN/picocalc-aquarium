/*
 * fish.c - the fish (see fish.h). Portable C, integer only.
 *
 * A fish has a position and a speed in 1/256 pixel, a facing (+1 right, -1
 * left) and a plan: a speed to swim at and a depth to head for, renewed every
 * few seconds. Reef fish follow their own plans; a clownfish keeps close to
 * its anemone. The sardines and the chromis follow leaders that nobody sees:
 * a leader follows a plan like any fish, and each fish heads for its own
 * place round it, which drifts a little, so the school stays loose. A fish
 * that sees food swims for it; a startled one flees; at night most rest low
 * and slow. The ocean wraps round, so a fish never meets a wall.
 *
 * A turn takes FISH_TURN_TICKS: the fish thins to nothing, comes out facing
 * the other way and widens again.
 *
 * Drawing is by columns: a fish is a stack of one pixel wide upright strips,
 * counted from its nose back, so the same code draws it facing either way and
 * a turn only has to squeeze the columns together. Young fish (life mode) are
 * drawn smaller: the shape is scaled before it is drawn.
 *
 * Author: Thomas Dzubin (the aquarium's fish); the ocean rework builds on it.
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "art.h"
#include "decor.h"
#include "fish.h"
#include "fixmath.h"
#include "food.h"
#include "life.h"
#include "light.h"
#include "plants.h"
#include "render.h"
#include "settings.h"
#include "sprite.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int32_t  x, y;          /* world position of the centre, 1/256 pixel    */
    int16_t  vx, vy;        /* speed, 1/256 pixel per tick                  */
    int16_t  tspeed;        /* the speed it means to swim at                */
    int16_t  ty;            /* the depth (pixels) it is heading for         */
    uint16_t timer;         /* ticks until its next plan                    */
    int16_t  kx, ky;        /* where it was last drawn, whole pixels        */
    int16_t  fx, fy;        /* the food it is after                         */
    uint16_t age;           /* life mode: minutes                           */
    uint16_t puff_t;        /* pufferfish: ticks since it puffed (0: not)   */
    uint8_t  kframe;        /* tail pose it was last drawn with             */
    uint8_t  kturn;         /* it was last drawn in the middle of a turn    */
    uint8_t  kstage, kpuff; /* size and puff it was last drawn with         */
    uint8_t  tail;          /* tail phase, 256 a cycle                      */
    uint8_t  turn;          /* ticks of the turn still to go, 0: not turning */
    uint8_t  flee;          /* ticks of fleeing still to go                 */
    uint8_t  seeking;       /* it is after food at (fx, fy)                 */
    uint8_t  look;          /* which of its kind's looks                    */
    uint8_t  hunger;        /* life mode: 0 fed .. 255 starving             */
    uint8_t  secs;          /* life mode: seconds into the minute           */
    uint8_t  shelter;       /* night: it is making for a cave's hollow      */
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
static uint8_t  lead_live[SPECIES_COUNT];
static uint8_t  first[SPECIES_COUNT];       /* first slot of each kind     */
static int8_t   details[SPECIES_COUNT];
static int      art_style = -1;
static uint32_t art_gen;
static uint32_t rng_state = 1;
static uint32_t ticks;
static uint16_t breed_secs;
static uint8_t  hunger_secs;
static uint8_t  born[SPECIES_COUNT];        /* for the looks of the young  */
/* a school parting round a shark: where the shark is (split_on: it is near) */
static uint8_t  split_on[SPECIES_COUNT];
static int16_t  split_x[SPECIES_COUNT], split_y[SPECIES_COUNT];
static int8_t   split_f[SPECIES_COUNT];

/* the trench: where the deep kinds keep to */
#define DEEP_X0  (TRENCH_X0 + TRENCH_SLOPE / 2)
#define DEEP_X1  (TRENCH_X0 + TRENCH_W - TRENCH_SLOPE / 2)
static void sprites_forget(void);

/* ===================================================================== */
/*  Small helpers                                                         */
/* ===================================================================== */
static uint32_t rnd(void)
{
    return rng_next(&rng_state);
}

static int rnd_range(int lo, int hi)
{
    return rng_range(&rng_state, lo, hi);
}

void fish_reseed(uint32_t seed)
{
    rng_state = seed ? seed : 1;
}

static int species_of(int idx)
{
    for (int sp = SPECIES_COUNT - 1; sp >= 0; sp--)
        if (idx >= first[sp])
            return sp;
    return 0;
}

static int stage_of(const Fish *p, int sp)
{
    const SpeciesDef *d = &SPECIES[sp];

    if (!life_on() || p->age >= d->mature_min)
        return FISH_STAGES - 1;
    return p->age * 2 >= d->mature_min ? 1 : 0;
}

/* how puffed up (0..256) and as which of the kept pictures */
static int puff_amount(const Fish *p)
{
    int t = p->puff_t;

    if (t == 0)
        return 0;
    if (t < PUFF_GROW)
        return t * 256 / PUFF_GROW;
    t -= PUFF_GROW;
    if (t < PUFF_HOLD)
        return 256;
    t -= PUFF_HOLD;
    if (t < PUFF_SHRINK)
        return 256 - t * 256 / PUFF_SHRINK;
    return 0;
}

static int puff_stage(const Fish *p)
{
    return (puff_amount(p) * (PUFF_STAGES - 1) + 128) / 256;
}

/* the kind's shape at a size: everything scaled by pct */
static void scaled(int sp, int pct, SpeciesDef *d)
{
    *d = SPECIES[sp];
    if (pct >= 100)
        return;
#define SC(v, lo) do { int t_ = (v) * pct / 100; (v) = (uint8_t)(t_ < (lo) ? (lo) : t_); } while (0)
    SC(d->rx, 3);
    SC(d->ry, 1);
    SC(d->tail_len, 2);
    SC(d->tail_half, 1);
    SC(d->fin_top, 0);
    SC(d->fin_bottom, 0);
    SC(d->eye_back, 1);
    SC(d->eye_up, 0);
#undef SC
}

/* half width and half height of the box a fish is redrawn in (full size) */
static void extent(int sp, int *hx, int *hy)
{
    const SpeciesDef *d = &SPECIES[sp];
    int fin = d->fin_top > d->fin_bottom ? d->fin_top : d->fin_bottom;
    int tall = d->ry + fin;
    int tail = d->tail_half + FISH_WAG_MAX;

    if (sp == SP_PUFFER && tall < d->rx + 4)
        tall = d->rx + 4;                   /* puffed, with spines       */
    if (d->tail_kind == TAIL_CRESCENT)
        tail = d->tail_half * 3 / 2 + FISH_WAG_MAX;
    if (sp == SP_ANGLER)
        tall += 7;                          /* the lure on its stalk     */
    *hx = d->rx + d->tail_len + FISH_MARGIN + 2;
    if (d->fin_kind == FIN_BANNER)
        *hx += 5;                           /* the trailing banner       */
    *hy = (tall > tail ? tall : tail) + FISH_MARGIN;
    if (art_style == ART_PIXEL) {
        for (int ps = 0; ps < PUFF_STAGES; ps += PUFF_STAGES - 1) {
            int id = art_for_fish(sp, ps);
            const ArtPic *a = id >= 0 ? art_get(id) : 0;

            if (a) {
                if (a->w / 2 + 2 > *hx)
                    *hx = a->w / 2 + 2;
                if (a->h / 2 + 2 > *hy)
                    *hy = a->h / 2 + 2;
            }
        }
    }
}

static void mark_fish(int sp, int xi, int yi)
{
    int hx, hy;

    extent(sp, &hx, &hy);
    rd_dirty_world(xi - hx, yi - hy, 2 * hx + 1, 2 * hy + 1);
}

static int frame_of(const Fish *p, int sp)
{
    return details[sp] >= 2 ? (p->tail >> 6) & 3 : 0;
}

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
        p->f = (int8_t)-p->f;
}

static void face(Fish *p, int dir)
{
    if (dir != 0 && (dir > 0) != (p->f > 0))
        start_turn(p);
}

static int night_rest(int sp)
{
    return sp != SP_SHARK && !SPECIES[sp].deep && light_is_night();
}

/* a new plan: a speed, a depth not far from the present one, a time */
static void new_plan(Fish *p, int sp, int slot)
{
    const SpeciesDef *d = &SPECIES[sp];
    int yi = (int)(p->y >> 8);

    p->tspeed = (int16_t)rnd_range(d->speed_min, d->speed_max);
    if (p->tspeed < FISH_PAUSE_BELOW && d->speed_min < FISH_PAUSE_BELOW)
        p->tspeed = 0;
    p->ty = (int16_t)clamp(yi + rnd_range(-FISH_DEPTH_RANGE, FISH_DEPTH_RANGE),
                           d->y_min, d->y_max);
    p->timer = (uint16_t)rnd_range(FISH_TIMER_MIN, FISH_TIMER_MAX);

    if (d->deep) {                          /* it keeps to the trench     */
        int xi = (int)(p->x >> 8);

        if (xi < DEEP_X0 + 20)
            face(p, 1);
        else if (xi > DEEP_X1 - 20)
            face(p, -1);
        else if (rnd() % FISH_REVERSE_ODDS == 0)
            start_turn(p);
        return;
    }
    if (sp == SP_CLOWN) {
        int ax, ay;

        if (plants_anemone(slot / 2, &ax, &ay)) {
            int dx = wrap_dx((int)(p->x >> 8), ax);

            p->ty = (int16_t)clamp(ay + rnd_range(-10, 6), d->y_min, d->y_max);
            p->tspeed = (int16_t)(p->tspeed / 2);
            if (iabs(dx) > CLOWN_HOME_R)
                face(p, dx);
            else if (rnd() % 3 == 0)
                start_turn(p);
            return;
        }
    }
    if (sp == SP_HAWK && rnd() % 3 != 0) {  /* perched, watching          */
        p->tspeed = 0;
        p->ty = (int16_t)rnd_range(d->y_max - 30, d->y_max);
    }
    if (sp == SP_WRASSE && !light_is_night() && rnd() % 2 == 0) {
        /* the cleaner goes to see one of the big fish */
        int best = -1, bd = WRASSE_SEE;

        for (int k = 0; k < FISH_SLOTS[SP_GROUPER] + FISH_SLOTS[SP_PARROT]; k++) {
            int s = k < FISH_SLOTS[SP_GROUPER] ? SP_GROUPER : SP_PARROT;
            const Fish *g = &fishes[first[s] + (k < FISH_SLOTS[SP_GROUPER] ? k : k - FISH_SLOTS[SP_GROUPER])];
            int dd;

            if (!g->live)
                continue;
            dd = iabs(wrap_dx((int)(p->x >> 8), (int)(g->x >> 8))) +
                 iabs((int)(g->y >> 8) - yi);
            if (dd < bd) {
                bd = dd;
                best = (int)(g - fishes);
            }
        }
        if (best >= 0) {
            int dx = wrap_dx((int)(p->x >> 8), (int)(fishes[best].x >> 8));

            p->ty = (int16_t)clamp((int)(fishes[best].y >> 8) + rnd_range(-6, 6),
                                   d->y_min, d->y_max);
            if (iabs(dx) > 14)
                face(p, dx);
            else
                p->tspeed = (int16_t)(p->tspeed / 3);
            p->timer = (uint16_t)(p->timer / 2 + 1);
            return;
        }
    }
    p->shelter = 0;
    if (night_rest(sp)) {
        int n = decor_cave_count();

        if (n > 0 && !d->school && sp != SP_CLOWN &&
            (slot + sp) % CAVE_SHELTER_ODDS == 0) {
            int cx, cy, chx, ch;

            decor_cave((slot * 3 + sp) % n, &cx, &cy, &chx, &ch);
            int dx = wrap_dx((int)(p->x >> 8), cx);

            if (iabs(dx) < CAVE_SHELTER_SEE && cy - ch / 2 >= d->y_min) {
                p->shelter = 1;
                p->ty = (int16_t)(cy - ch / 2 + rnd_range(-ch / 5, ch / 5));
                if (iabs(dx) > chx - d->rx - 2) {
                    face(p, dx);            /* make for the hollow        */
                    p->tspeed = (int16_t)(d->speed_min + d->speed_max) / 2;
                } else {
                    p->tspeed = (int16_t)(d->speed_min / 3);
                    if (rnd() % 2 == 0)
                        start_turn(p);      /* drift to and fro inside    */
                    p->timer = (uint16_t)(p->timer / 2);
                }
                return;
            }
        }
        p->ty = (int16_t)rnd_range(d->y_max - FISH_NIGHT_BAND, d->y_max);
        p->tspeed = (int16_t)(p->tspeed * FISH_NIGHT_PCT / 100);
        return;
    }
    if (life_on() && p->hunger >= LIFE_HUNGRY)
        p->tspeed = (int16_t)(p->tspeed * 3 / 4);
    if (rnd() % FISH_BURST_ODDS == 0) {
        p->tspeed = (int16_t)(d->speed_max * FISH_BURST_PCT / 100);
        p->timer = (uint16_t)rnd_range(FISH_BURST_MIN, FISH_BURST_MAX);
    }
    if (rnd() % FISH_REVERSE_ODDS == 0)
        start_turn(p);
}

/* food: look for a sinking flake now and then, swim for it, eat it */
static void look_for_food(Fish *p, int idx)
{
    int fx, fy;

    if (((ticks + (uint32_t)idx) & 7) != 0)
        return;
    if (food_nearest((int)(p->x >> 8), (int)(p->y >> 8), FOOD_SEE_FISH, 0, &fx, &fy) >= 0) {
        p->seeking = 1;
        p->fx = (int16_t)fx;
        p->fy = (int16_t)fy;
    } else {
        p->seeking = 0;
    }
}

static void try_bite(Fish *p)
{
    int fx, fy;
    int i = food_nearest((int)(p->x >> 8), (int)(p->y >> 8), FOOD_BITE + 3, 0, &fx, &fy);

    if (i >= 0) {
        food_eat(i);
        p->hunger = (uint8_t)(p->hunger > FOOD_HUNGER_EAT ? p->hunger - FOOD_HUNGER_EAT : 0);
        p->seeking = 0;
        life_fed();
    }
}

/* a fish on its own: plans, food, fleeing, speed towards its aim */
static void steer_alone(Fish *p, int sp, int slot, int idx)
{
    const SpeciesDef *d = &SPECIES[sp];
    int tv;

    if (p->turn) {
        turn_step(p);
    } else {
        if (p->timer > 0)
            p->timer--;
        if (p->timer == 0)
            new_plan(p, sp, slot);
    }

    if (SPECIES[sp].deep && !p->turn) {
        int xi = (int)(p->x >> 8);

        if ((xi < DEEP_X0 && p->f < 0) || (xi > DEEP_X1 && p->f > 0))
            start_turn(p);
    }
    if (sp != SP_SHARK && food_count() > 0 && !p->flee)
        look_for_food(p, idx);
    else
        p->seeking = 0;

    if (p->flee) {
        p->flee--;
        p->tspeed = (int16_t)(d->speed_max * FISH_FLEE_PCT / 100);
        if (p->flee == 0)
            p->timer = 1;
    } else if (p->seeking) {
        int dx = wrap_dx((int)(p->x >> 8), p->fx);

        if (!p->turn)
            face(p, iabs(dx) > 2 ? dx : 0);
        p->ty = (int16_t)clamp(p->fy, d->y_min - 30, d->y_max);
        p->tspeed = (int16_t)(d->speed_max * FISH_SEEK_PCT / 100);
        if (iabs(dx) < 10)
            p->tspeed = (int16_t)(p->tspeed / 3);
        try_bite(p);
    }

    if (p->turn > FISH_TURN_TICKS / 2)
        tv = 0;
    else if (p->turn)
        tv = p->f * (d->speed_min / 2 + 8);
    else
        tv = p->f * p->tspeed;
    p->vx = (int16_t)(p->vx + clamp(tv - p->vx, -FISH_ACC, FISH_ACC));
}

/* a school fish: head for its place round the leader */
static void steer_school(Fish *p, int sp, int slot, uint32_t tick)
{
    const SpeciesDef *d = &SPECIES[sp];
    const Fish *ld = &lead[sp];
    int ox = SCHOOL_OFF[slot % SCHOOL_PLACES][0];
    int oy = SCHOOL_OFF[slot % SCHOOL_PLACES][1];
    int dx, want;

    if (night_rest(sp)) {                   /* closer together at night */
        ox /= 2;
        oy /= 2;
    }
    ox += (sin_q8((int)(tick >> 3) + slot * 41) * FISH_SWIM_X) >> 8;
    oy += (sin_q8((int)(tick >> 4) + slot * 23) * FISH_SWIM_Y) >> 8;
    if (split_on[sp]) {
        /* the school parts round the shark: each fish's place is pushed
         * away from the shark's line, up or down by which side it is on,
         * and out of the way ahead; when the shark has gone the places
         * come back together */
        int tx = (int)(ld->x >> 8) + ox, ty = (int)(ld->y >> 8) + oy;
        int sx = wrap_dx(split_x[sp], tx), sy = ty - split_y[sp];
        int dist = iabs(sx) + iabs(sy);

        if (dist < SPLIT_R) {
            int push = SPLIT_R - dist;

            oy += (sy >= 0 ? push : -push) * 3 / 4;
            if (sx * split_f[sp] > 0)       /* ahead of it: aside, forward */
                ox += split_f[sp] * push / 3;
        }
    }
    dx = wrap_dx((int)(p->x >> 8), (int)(ld->x >> 8) + ox);

    p->ty = (int16_t)clamp((int)(ld->y >> 8) + oy, d->y_min - 30, d->y_max);
    want = ld->vx + clamp(dx * FISH_PULL, -FISH_PULL_MAX, FISH_PULL_MAX);
    if (split_on[sp]) {                     /* hurry to the new place     */
        want += clamp(dx * FISH_PULL, -FISH_PULL_MAX, FISH_PULL_MAX);
        p->y += clamp((int)(((int32_t)p->ty * 256 - p->y) / 12), -200, 200);
    }
    if (p->flee) {
        p->flee--;
        want = p->f * FISH_VMAX;
    }
    want = clamp(want, -FISH_VMAX, FISH_VMAX);

    if (p->turn)
        turn_step(p);
    else if (iabs(p->vx) > FISH_FLIP_MIN && ((p->vx > 0) != (p->f > 0)))
        start_turn(p);
    p->vx = (int16_t)(p->vx + clamp(want - p->vx, -FISH_ACC, FISH_ACC));
    if (food_count() > 0 && ((tick + (uint32_t)slot) & 3) == 0)
        try_bite(p);
}

/* depth: ease towards the planned depth, then move and flap the tail */
static void advance(Fish *p, const SpeciesDef *d)
{
    int floor_y, low;

    int32_t want = clamp((int)((((int32_t)p->ty << 8) - p->y) >> 5),
                         -FISH_VY_MAX, FISH_VY_MAX);

    p->vy = (int16_t)(p->vy + clamp((int)want - p->vy, -FISH_VACC, FISH_VACC));
    p->x = wrap_x256(p->x + p->vx);
    p->y += p->vy;
    floor_y = tank_sand_top((int)(p->x >> 8)) - d->ry - 3;
    low = p->shelter || d->y_max > floor_y ? floor_y : d->y_max;
    p->y = (int32_t)clamp((int)(p->y >> 8), d->y_min - 30, low) * 256 +
           (int32_t)(p->y & 255);
    p->tail = (uint8_t)(p->tail + FISH_TAIL_BASE + (iabs(p->vx) >> FISH_TAIL_SHIFT));
}

/* ===================================================================== */
/*  Coming and going                                                      */
/* ===================================================================== */
static void place_anywhere(Fish *p, int sp)
{
    const SpeciesDef *d = &SPECIES[sp];

    p->x = (int32_t)(d->deep ? rnd_range(DEEP_X0, DEEP_X1)
                             : rnd_range(0, WORLD_W - 1)) * 256;
    p->y = (int32_t)rnd_range(d->y_min, d->y_max) * 256;
    p->f = (rnd() & 1) ? 1 : -1;
    p->tspeed = (int16_t)rnd_range(d->speed_min, d->speed_max);
    p->vx = (int16_t)(p->f * p->tspeed);
}

static void spawn(Fish *p, int sp, int slot)
{
    const SpeciesDef *d = &SPECIES[sp];

    if (d->school) {
        const Fish *ld = &lead[sp];
        int xi = (int)(ld->x >> 8) + SCHOOL_OFF[slot % SCHOOL_PLACES][0];
        int yi = (int)(ld->y >> 8) + SCHOOL_OFF[slot % SCHOOL_PLACES][1];

        p->x = (int32_t)wrap_x(xi) * 256;
        p->y = (int32_t)clamp(yi, d->y_min, d->y_max) * 256;
        p->f = ld->f;
        p->tspeed = ld->tspeed;
        p->vx = ld->vx;
    } else {
        int ax, ay;

        place_anywhere(p, sp);
        if (sp == SP_CLOWN && plants_anemone(slot / 2, &ax, &ay)) {
            p->x = (int32_t)wrap_x(ax + rnd_range(-12, 12)) * 256;
            p->y = (int32_t)clamp(ay, d->y_min, d->y_max) * 256;
        }
    }
    p->vy = 0;
    p->ty = (int16_t)(p->y >> 8);
    p->timer = (uint16_t)rnd_range(FISH_TIMER_MIN, FISH_TIMER_MAX);
    p->turn = 0;
    p->flee = 0;
    p->seeking = 0;
    p->shelter = 0;
    p->puff_t = 0;
    p->tail = (uint8_t)rnd();
    p->look = (uint8_t)(slot % FISH_LOOK_N[sp]);
    p->age = d->mature_min;                 /* grown up                   */
    p->hunger = 0;
    p->secs = (uint8_t)rnd_range(0, 59);
    p->live = 1;
    p->kx = (int16_t)(p->x >> 8);
    p->ky = (int16_t)(p->y >> 8);
    p->kframe = (uint8_t)frame_of(p, sp);
    p->kturn = 0;
    p->kstage = (uint8_t)stage_of(p, sp);
    p->kpuff = 0;
    mark_fish(sp, p->kx, p->ky);
}

static void make_firsts(void)
{
    int n = 0;

    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        first[sp] = (uint8_t)n;
        n += FISH_SLOTS[sp];
    }
}

void fish_apply_settings(void)
{
    if (first[SPECIES_COUNT - 1] == 0) {
        make_firsts();
        for (int sp = 0; sp < SPECIES_COUNT; sp++)
            details[sp] = -1;
    }
    int style = settings_count(ROW_ART);

    if (style != art_style || art_gen != art_generation()) {
        art_style = style;
        art_gen = art_generation();
        sprites_forget();
        for (int i = 0; i < FISH_MAX; i++)
            if (fishes[i].live)
                mark_fish(species_of(i), fishes[i].kx, fishes[i].ky);
    }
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
                Fish *p = &fishes[first[sp] + i];
                if (p->live)
                    mark_fish(sp, p->kx, p->ky);
            }
            details[sp] = (int8_t)det;
            sprites_forget();
        }
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            Fish *p = &fishes[first[sp] + i];

            if (i < n && !p->live) {
                spawn(p, sp, i);
            } else if (i >= n && p->live) {
                mark_fish(sp, p->kx, p->ky);
                p->live = 0;
            }
        }
    }
}

/* ===================================================================== */
/*  Startles and the sharks                                               */
/* ===================================================================== */
static void scare(Fish *p, int sp, int from_x, int from_y)
{
    int dx = wrap_dx(from_x, (int)(p->x >> 8));

    if (sp == SP_PUFFER) {
        if (p->puff_t == 0 || p->puff_t > PUFF_GROW + PUFF_HOLD)
            p->puff_t = 1;
        return;                             /* puffing is its defence     */
    }
    p->flee = FISH_FLEE_TICKS;
    p->seeking = 0;
    face(p, dx >= 0 ? 1 : -1);
    if ((int)(p->y >> 8) > from_y)
        p->ty = (int16_t)clamp((int)(p->y >> 8) + 40, SPECIES[sp].y_min, SPECIES[sp].y_max);
    else
        p->ty = (int16_t)clamp((int)(p->y >> 8) - 40, SPECIES[sp].y_min, SPECIES[sp].y_max);
}

static int near(const Fish *p, int x, int y, int r)
{
    return iabs(wrap_dx(x, (int)(p->x >> 8))) < r && iabs((int)(p->y >> 8) - y) < r;
}

void fish_startle(int x, int y, int radius)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        if (SPECIES[sp].school && lead_live[sp] && near(&lead[sp], x, y, radius))
            scare(&lead[sp], sp, x, y);
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            Fish *p = &fishes[first[sp] + i];

            if (p->live && sp != SP_SHARK && near(p, x, y, radius))
                scare(p, sp, x, y);
        }
    }
}

/* each tick: is a shark going through a school? the nearest one to its
 * leader, within SPLIT_SEE */
static void school_watch(void)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        int best = SPLIT_SEE;

        split_on[sp] = 0;
        if (!SPECIES[sp].school || SPECIES[sp].deep || !lead_live[sp])
            continue;
        int lx = (int)(lead[sp].x >> 8), ly = (int)(lead[sp].y >> 8);

        for (int i = 0; i < FISH_SLOTS[SP_SHARK]; i++) {
            const Fish *s = &fishes[first[SP_SHARK] + i];

            if (!s->live)
                continue;
            int sx = (int)(s->x >> 8), sy = (int)(s->y >> 8);
            int dd = iabs(wrap_dx(lx, sx)) + iabs(sy - ly);

            if (dd < best) {
                best = dd;
                split_on[sp] = 1;
                split_x[sp] = (int16_t)sx;
                split_y[sp] = (int16_t)sy;
                split_f[sp] = s->f;
            }
        }
    }
}

static void shark_patrol(void)
{
    for (int i = 0; i < FISH_SLOTS[SP_SHARK]; i++) {
        const Fish *s = &fishes[first[SP_SHARK] + i];

        if (!s->live)
            continue;
        int sx = (int)(s->x >> 8), sy = (int)(s->y >> 8);

        for (int sp = 0; sp < SPECIES_COUNT; sp++) {
            if (sp == SP_SHARK || SPECIES[sp].deep || SPECIES[sp].school)
                continue;                   /* schools part instead      */
            for (int k = 0; k < FISH_SLOTS[sp]; k++) {
                Fish *p = &fishes[first[sp] + k];

                if (p->live && !p->flee && near(p, sx, sy, SHARK_SCARE_R))
                    scare(p, sp, sx, sy);
            }
        }
    }
}

void fish_food_dropped(void)
{
    /* the fish look for it at their next look; nothing to do now */
}

/* ===================================================================== */
/*  One tick                                                              */
/* ===================================================================== */
void fish_update(uint32_t tick)
{
    ticks = tick;
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        if (lead_live[sp]) {
            steer_alone(&lead[sp], sp, 0, sp);
            advance(&lead[sp], &SPECIES[sp]);
        }
    }
    if (tick % 15 == 0)
        shark_patrol();
    school_watch();

    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            int idx = first[sp] + i;
            Fish *p = &fishes[idx];
            int xi, yi, frame, stage, pf;

            if (!p->live)
                continue;
            if (SPECIES[sp].school)
                steer_school(p, sp, i, tick);
            else
                steer_alone(p, sp, i, idx);
            advance(p, &SPECIES[sp]);
            if (p->puff_t) {
                p->puff_t++;
                if (p->puff_t > PUFF_GROW + PUFF_HOLD + PUFF_SHRINK)
                    p->puff_t = 0;
            }

            xi = (int)(p->x >> 8);
            yi = (int)(p->y >> 8);
            if ((sp == SP_ANGLER && (tick & 15) == 0) ||
                (sp == SP_LANTERN && (tick & 31) == 0))
                mark_fish(sp, xi, yi);      /* the lights pulse           */
            frame = frame_of(p, sp);
            stage = stage_of(p, sp);
            pf = puff_stage(p);
            if (xi != p->kx || yi != p->ky || frame != p->kframe ||
                p->turn || p->kturn || stage != p->kstage || pf != p->kpuff) {
                mark_fish(sp, p->kx, p->ky);
                mark_fish(sp, xi, yi);
                p->kx = (int16_t)xi;
                p->ky = (int16_t)yi;
                p->kframe = (uint8_t)frame;
                p->kturn = p->turn != 0;
                p->kstage = (uint8_t)stage;
                p->kpuff = (uint8_t)pf;
            }
        }
    }
}

/* ===================================================================== */
/*  Following                                                             */
/* ===================================================================== */
int fish_pos(int idx, int *x, int *y)
{
    if (idx < 0 || idx >= FISH_MAX || !fishes[idx].live)
        return 0;
    *x = fishes[idx].kx;
    *y = fishes[idx].ky;
    return 1;
}

const char *fish_name(int idx)
{
    return SPECIES_NAME[species_of(idx)];
}

/* ===================================================================== */
/*  Life mode                                                             */
/* ===================================================================== */
int fish_count_live(void)
{
    int n = 0;

    for (int i = 0; i < FISH_MAX; i++)
        n += fishes[i].live;
    return n;
}

int fish_hunger_average(void)
{
    int n = 0, sum = 0;

    for (int i = 0; i < FISH_MAX; i++)
        if (fishes[i].live) {
            n++;
            sum += fishes[i].hunger;
        }
    return n ? sum / n : 0;
}

/* fish slot i of kind sp is gone: the last of its kind takes its slot, so
 * the first n slots stay the ones in the sea */
static void remove_fish(int sp, int i)
{
    int n = settings_count(FISH_ROW[sp]);
    Fish *p = &fishes[first[sp] + i];

    mark_fish(sp, p->kx, p->ky);
    if (n > 0 && i < n - 1)
        *p = fishes[first[sp] + n - 1];
    if (n > 0) {
        fishes[first[sp] + n - 1].live = 0;
        settings_set_count(FISH_ROW[sp], n - 1);
    } else {
        p->live = 0;
    }
}

static void breed(int sp)
{
    int n = settings_count(FISH_ROW[sp]);
    int adults = 0, parent = -1;

    if (n >= FISH_SLOTS[sp])
        return;
    for (int i = 0; i < n; i++) {
        const Fish *p = &fishes[first[sp] + i];

        if (p->live && stage_of(p, sp) == FISH_STAGES - 1 && p->hunger < LIFE_HUNGRY) {
            adults++;
            parent = i;
        }
    }
    if (adults < 2 || rnd() % LIFE_BREED_ODDS != 0)
        return;

    Fish *young = &fishes[first[sp] + n];
    const Fish *par = &fishes[first[sp] + parent];

    spawn(young, sp, n);
    young->x = par->x;
    young->y = par->y;
    young->kx = par->kx;
    young->ky = par->ky;
    young->age = 0;
    young->look = (uint8_t)(born[sp]++ % FISH_LOOK_N[sp]);
    young->kstage = (uint8_t)stage_of(young, sp);
    settings_set_count(FISH_ROW[sp], n + 1);
    mark_fish(sp, young->kx, young->ky);

    static const char *const fmt = "A YOUNG ";
    static char text[NOTICE_LEN];
    int k = 0;

    for (const char *s = fmt; *s && k < NOTICE_LEN - 1; s++)
        text[k++] = *s;
    for (const char *s = SPECIES_NAME[sp]; *s && k < NOTICE_LEN - 2; s++)
        text[k++] = *s;
    text[k++] = '!';
    text[k] = 0;
    life_notice(text);
}

void fish_life_second(int happiness)
{
    int hunger_up = 0;

    if (++hunger_secs >= LIFE_HUNGER_SECS) {
        hunger_secs = 0;
        hunger_up = 1;
    }
    for (int sp = 0; sp < SPECIES_COUNT; sp++) {
        const SpeciesDef *d = &SPECIES[sp];

        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            Fish *p = &fishes[first[sp] + i];

            if (!p->live)
                continue;
            if (++p->secs >= 60) {
                p->secs = 0;
                if (p->age < 65000)
                    p->age++;
            }
            if (hunger_up && p->hunger < 255)
                p->hunger++;
            if (p->hunger >= LIFE_STARVING && rnd() % LIFE_STARVE_ODDS == 0) {
                remove_fish(sp, i);
                life_notice("A FISH DIED OF HUNGER");
                i--;
                continue;
            }
            if (p->age > d->life_min && rnd() % LIFE_OLD_ODDS == 0) {
                remove_fish(sp, i);
                life_notice("A FISH DIED OF OLD AGE");
                i--;
                continue;
            }
        }
    }
    if (++breed_secs >= LIFE_BREED_SECS) {
        breed_secs = 0;
        if (happiness >= LIFE_BREED_HAPPY)
            for (int sp = 0; sp < SPECIES_COUNT; sp++)
                if (settings_count(FISH_ROW[sp]) >= 2)
                    breed(sp);
    }
}

/* four bytes a slot: age (two), hunger, look */
int fish_life_pack(uint8_t *buf, int max)
{
    int n = 0;

    for (int i = 0; i < FISH_MAX && n + 4 <= max; i++) {
        buf[n++] = (uint8_t)(fishes[i].age & 255);
        buf[n++] = (uint8_t)(fishes[i].age >> 8);
        buf[n++] = fishes[i].hunger;
        buf[n++] = fishes[i].look;
    }
    return n;
}

void fish_life_unpack(const uint8_t *buf, int len)
{
    for (int i = 0; i < FISH_MAX && (i + 1) * 4 <= len; i++) {
        Fish *p = &fishes[i];
        int sp = species_of(i);

        if (!p->live)
            continue;
        p->age = (uint16_t)(buf[i * 4] | (buf[i * 4 + 1] << 8));
        p->hunger = buf[i * 4 + 2];
        p->look = (uint8_t)(buf[i * 4 + 3] % FISH_LOOK_N[sp]);
        mark_fish(sp, p->kx, p->ky);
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

static int body_h(const SpeciesDef *d, int u)
{
    int rx2 = d->rx * d->rx;
    int h2 = d->ry * d->ry * (rx2 - u * u) / rx2;
    int h = 0;

    if (h2 <= 0)
        return 0;
    while ((2 * h + 1) * (2 * h + 1) <= 4 * h2)
        h++;
    return h;
}

/* a long fin along the top (sign -1) or the bottom (sign +1) of the body */
static void draw_fin(Canvas *c, const Pose *ps, const SpeciesDef *d, int sign,
                     int height, uint16_t col)
{
    int u0 = -(d->rx - 1);
    int u1 = d->rx / 2;
    int span = u1 - u0;

    if (height == 0 || span <= 0)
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

/* a shark's dorsal fin: a tall triangle swept back, and a pectoral fin */
static void draw_dorsal(Canvas *c, const Pose *ps, const SpeciesDef *d,
                        const FishLook *lk, int det)
{
    int ua = d->rx / 4, ub = -d->rx / 6;

    for (int u = ua; u >= ub - 2; u--) {
        int h = body_h(d, u);
        int fh = u >= ub ? d->fin_top * (ua - u) / (ua - ub + 1) : d->fin_top * (u - ub + 3) / 4;

        if (fh <= 0)
            continue;
        strip(c, ps, u, -h - fh, -h, lk->fin);
        if (det >= 3 && fh >= 3)
            strip(c, ps, u, -h - fh, -h - fh + 1, lk->mark1);       /* black tip */
    }
    if (det >= 2) {
        int up = d->rx / 3;

        for (int k = 0; k < d->fin_bottom * 3; k++) {
            int h = body_h(d, up - k);
            strip(c, ps, up - k, h, h + (d->fin_bottom * 3 - k) / 3, lk->fin);
        }
    }
}

/* a lionfish: a crown of tall striped spines on top, and wide striped
 * pectoral fans spread down and back */
static void draw_spines(Canvas *c, const Pose *ps, const SpeciesDef *d,
                        const FishLook *lk, int det)
{
    for (int u = d->rx / 2; u >= -d->rx + 1; u -= 2) {  /* tall at the front */
        int h = body_h(d, u);
        int fh = d->fin_top * (u + d->rx + 2) / (d->rx * 3 / 2 + 2);
        int lean = 0;

        for (int v = 0; v < fh; v++) {
            if (v > 2 && (v & 3) == 0)
                lean++;                     /* the spines lean back       */
            strip(c, ps, u - lean, -h - v - 1, -h - v - 1,
                  det >= 3 && ((v >> 1) & 1) ? lk->mark1 : lk->fin);
        }
    }
    for (int u = -d->rx / 2; u >= -d->rx + 1; u--) {   /* a low back fin */
        int h = body_h(d, u);
        strip(c, ps, u, h, h + 2, lk->fin);
    }
}

/* and its wide pectoral fans, spread down and back over the body */
static void draw_fans(Canvas *c, const Pose *ps, const SpeciesDef *d,
                      const FishLook *lk, int det)
{
    int u0 = d->rx / 3, v0 = body_h(d, u0) / 3;

    for (int k = 0; k < 5; k++) {           /* ray by ray                 */
        int len = d->fin_bottom + 5 - k / 2;

        for (int j = 0; j < len; j++)
            strip(c, ps, u0 - j * (k + 1) / 4, v0 + j * (5 - k) / 4,
                  v0 + j * (5 - k) / 4,
                  det >= 3 && ((j >> 1) & 1) ? lk->mark1 : lk->fin);
    }
}

/* a moorish idol: a tall fin rising from the front of the back that
 * sweeps up and away into a long trailing banner, and a deep fin below */
static void draw_banner(Canvas *c, const Pose *ps, const SpeciesDef *d,
                        const FishLook *lk)
{
    int top = d->ry + d->fin_top;

    for (int u = d->rx / 3; u >= -d->rx - d->tail_len - 4; u--) {
        int h = u > -d->rx ? body_h(d, u) : 0;
        int n = d->rx / 3 - u;              /* 0 at the front            */
        int vtop = -top + n / 3;            /* the banner tip goes back  */

        if (u > -d->rx / 3)
            strip(c, ps, u, vtop, -h, lk->fin);
        else
            strip(c, ps, u, vtop, vtop + (u > -d->rx ? 1 : 0), COL_BANNER);
    }
    for (int u = d->rx / 4; u >= -d->rx + 1; u--) {
        int h = body_h(d, u);
        int fh = d->fin_bottom * (d->rx + u) / (d->rx + d->rx / 4);

        strip(c, ps, u, h, h + fh, lk->fin);
    }
}

static void draw_tail(Canvas *c, const Pose *ps, const SpeciesDef *d,
                      const FishLook *lk, int wag)
{
    for (int k = 0; k < d->tail_len; k++) {
        int half = d->tail_half * (k + 1) / d->tail_len;
        int shift = wag * (k + 1) / d->tail_len;
        int u = -(d->rx - 1) - k;

        if (half < 1)
            half = 1;
        if (d->tail_kind == TAIL_FAN || k < 2) {
            strip(c, ps, u, shift - half, shift + half, lk->tail);
        } else if (d->tail_kind == TAIL_FORK) {
            int th = 1 + k / 3;

            strip(c, ps, u, shift - half, shift - half + th, lk->tail);
            strip(c, ps, u, shift + half - th, shift + half, lk->tail);
        } else {                            /* crescent: upper lobe longer */
            int up = half * 3 / 2, lo = k < d->tail_len * 2 / 3 ? half * 2 / 3 : 0;
            int th = 1 + k / 4;

            strip(c, ps, u, shift - up, shift - up + th, lk->tail);
            if (lo)
                strip(c, ps, u, shift + lo - th, shift + lo, lk->tail);
        }
    }
}

/* the markings of each kind, drawn over the body at detail 3 */
static void draw_marks(Canvas *c, const Pose *ps, const SpeciesDef *d,
                       const FishLook *lk, int look)
{
    int rx = d->rx;

    switch (lk->mark) {
    case MK_SARDINE:
        for (int u = -rx + 1; u <= rx - 2; u++) {
            int h = body_h(d, u);
            strip(c, ps, u, -h, -h + (h > 1 ? 1 : 0), lk->mark1);
        }
        for (int u = rx - 4; u > -rx + 2; u -= 3)
            strip(c, ps, u, 0, 0, lk->mark2);
        break;
    case MK_CHROMIS:
        for (int u = -rx + 1; u <= rx - 1; u++)
            strip(c, ps, u, -body_h(d, u), -body_h(d, u), lk->mark1);
        break;
    case MK_CLOWN: {
        int bands[3] = { rx * 2 / 3 - 1, 0, -rx * 3 / 4 };
        for (int b = 0; b < 3; b++) {
            int u = bands[b];
            int h = body_h(d, u);
            int w = b == 2 ? 1 : 2;
            for (int k = 0; k < w; k++)
                strip(c, ps, u - k, -h, h, lk->mark1);
            strip(c, ps, u + 1, -body_h(d, u + 1), body_h(d, u + 1), lk->mark2);
            strip(c, ps, u - w, -body_h(d, u - w), body_h(d, u - w), lk->mark2);
        }
        break;
    }
    case MK_BTANG:
        for (int u = -rx + 2; u <= rx - 3; u++) {
            int h = body_h(d, u);
            int lo = u > 0 ? -h / 3 : (u > -rx / 2 ? 0 : h / 2);
            strip(c, ps, u, -h + 1, lo, lk->mark1);
        }
        strip(c, ps, -rx + 1, -1, 1, lk->mark2);
        break;
    case MK_YTANG:
        strip(c, ps, -rx + 2, 0, 0, lk->mark1);
        strip(c, ps, rx + 1, -1, 0, lk->body);          /* the snout   */
        strip(c, ps, rx + 2, -1, -1, lk->body);
        break;
    case MK_ANGEL:
        strip(c, ps, rx - 3, -body_h(d, rx - 3) + 1, -body_h(d, rx - 3) + 2, lk->mark1);
        strip(c, ps, rx - 4, -body_h(d, rx - 4) + 1, -body_h(d, rx - 4) + 2, lk->mark1);
        for (int u = -rx + 1; u <= rx - 2; u++) {
            int h = body_h(d, u);
            strip(c, ps, u, -h, -h, lk->mark1);
        }
        break;
    case MK_FRENCH:
        for (int u = -rx + 2; u <= rx - 2; u += 2)
            for (int v = -body_h(d, u) + 1; v < body_h(d, u); v += 3)
                strip(c, ps, u, v + (u & 2 ? 1 : 0), v + (u & 2 ? 1 : 0), lk->mark1);
        break;
    case MK_BUTTERFLY: {
        int ue = rx - d->eye_back;
        for (int u = -rx + 1; u <= -1; u++) {
            int h = body_h(d, u);
            strip(c, ps, u, -h, h / 2, lk->mark2);
        }
        for (int k = -1; k <= 0; k++)
            strip(c, ps, ue + k, -body_h(d, ue + k), body_h(d, ue + k), lk->mark1);
        if (look == 0)
            strip(c, ps, -rx / 2, -body_h(d, -rx / 2) + 1, -body_h(d, -rx / 2) + 2, lk->mark1);
        break;
    }
    case MK_PARROT:
        for (int u = -rx + 2; u <= rx / 3; u += 3) {
            int h = body_h(d, u);
            strip(c, ps, u, -h + 1, h - 1, lk->mark1);
        }
        strip(c, ps, rx, -1, 1, lk->mark2);             /* the beak    */
        strip(c, ps, rx + 1, -1, 0, lk->mark2);
        break;
    case MK_SPOTS:
    case MK_PUFFER:
        for (int u = -rx + 2; u <= rx - 2; u += 3)
            for (int v = -body_h(d, u) + 1; v < (lk->mark == MK_PUFFER ? 0 : body_h(d, u)); v += 3)
                if (((u * 7 + v * 13) & 3) != 0)
                    strip(c, ps, u, v, v, lk->mark1);
        break;
    case MK_SHARK:
        for (int k = 0; k < 3; k++) {
            int u = rx * 2 / 3 - k * 2;
            strip(c, ps, u, -1, 2, lk->mark2);          /* gill slits  */
        }
        break;
    case MK_LION:                                       /* bold bands  */
        for (int u = rx - 3; u > -rx + 1; u -= 3) {
            int h = body_h(d, u);
            strip(c, ps, u, -h, h, (u / 3) & 1 ? lk->mark1 : lk->mark2);
        }
        draw_fans(c, ps, d, lk, 3);
        break;
    case MK_IDOL: {                                     /* two black bands, a yellow saddle, a snout */
        int ua = rx - d->eye_back;
        for (int k = -1; k <= 1; k++)
            strip(c, ps, ua + k, -body_h(d, ua + k), body_h(d, ua + k), lk->mark1);
        for (int u = -rx / 3; u >= -rx / 3 - 2; u--)
            strip(c, ps, u, -body_h(d, u), body_h(d, u), lk->mark1);
        for (int u = -rx / 3 - 3; u >= -rx + 1; u--)
            strip(c, ps, u, -body_h(d, u), -body_h(d, u) / 3, lk->mark2);
        strip(c, ps, rx + 1, 1, 2, lk->mark2);
        strip(c, ps, rx + 2, 2, 2, lk->mark2);
        break;
    }
    case MK_BARRACUDA:                                  /* dark back, slanted bars, a jaw */
        for (int u = -rx + 1; u <= rx - 1; u++) {
            int h = body_h(d, u);
            strip(c, ps, u, -h, -h, lk->mark1);
        }
        for (int u = rx / 2; u > -rx + 3; u -= 4)
            strip(c, ps, u, -body_h(d, u) + 1, -body_h(d, u) + 1, lk->mark2);
        strip(c, ps, rx + 1, 0, 1, lk->body);
        strip(c, ps, rx + 2, 1, 1, lk->body);
        break;
    case MK_TRIGGER: {                                  /* picasso lines */
        int ue = rx - d->eye_back;
        for (int u = ue - 1; u >= -rx / 2; u--) {
            int v = (ue - u) / 3;
            strip(c, ps, u, v, v, lk->mark1);
            strip(c, ps, u, v + 2, v + 2, lk->mark2);
        }
        for (int u = -rx / 4; u >= -rx / 4 - 1; u--)
            strip(c, ps, u, -body_h(d, u), body_h(d, u) / 2, lk->mark2);
        strip(c, ps, rx, 0, 0, lk->mark1);              /* blue lips   */
        break;
    }
    case MK_LANTERN:                                    /* a row of photophores */
        for (int u = rx - 2; u > -rx + 1; u -= 2)
            strip(c, ps, u, body_h(d, u) - 1, body_h(d, u) - 1, lk->mark2);
        break;
    case MK_ANGLER: {                                   /* a big jaw of teeth and the stalk */
        for (int u = rx - 4; u <= rx; u++)
            strip(c, ps, u, 1 + ((u & 1) ? 0 : 1), 1 + ((u & 1) ? 0 : 1), lk->mark1);
        strip(c, ps, rx - 1, 0, 0, PIX(20, 12, 10));
        strip(c, ps, rx, 0, 0, PIX(20, 12, 10));
        for (int k = 0; k < 6; k++)                     /* the stalk   */
            strip(c, ps, rx - 3 + (k * 5) / 6, -d->ry - k, -d->ry - k, COL_LURE_STALK);
        break;
    }
    case MK_GRAMMA:                                     /* yellow behind */
        for (int u = -rx + 1; u <= -1; u++)
            strip(c, ps, u, -body_h(d, u), body_h(d, u), lk->mark1);
        strip(c, ps, rx - 1, -1, -1, lk->mark2);        /* the eye line */
        break;
    case MK_MANDARIN:                                   /* blue squiggles */
        for (int u = -rx + 2; u <= rx - 2; u++) {
            int h = body_h(d, u);
            int v = ((u & 3) == 0 ? -h / 2 : (u & 3) == 2 ? h / 2 : 0);
            strip(c, ps, u, v, v, lk->mark1);
            if ((u & 3) == 1)
                strip(c, ps, u, -h + 1, -h + 1, lk->mark2);
        }
        break;
    case MK_HAWK:                                       /* a dark band, pale belly */
        for (int u = -rx + 2; u <= rx - 2; u++) {
            int h = body_h(d, u);
            strip(c, ps, u, -h + 1, -h + 1, lk->mark1);
            strip(c, ps, u, h - 1, h, lk->mark2);
        }
        break;
    case MK_WRASSE:                                     /* a black stripe widening to the tail */
        for (int u = -rx + 1; u <= rx; u++) {
            int w = (rx - u) / (rx > 2 ? rx / 2 : 1);
            strip(c, ps, u, -w / 2, w / 2, lk->mark1);
            if (u < -rx / 2)
                strip(c, ps, u, -body_h(d, u), -body_h(d, u), lk->mark2);
        }
        break;
    default:
        break;
    }
}

/* the fish of one kind and look at a size, with the tail in one of its four
 * poses and puffed by puff (0..256), drawn as shapes */
static void draw_fish_shape(Canvas *c, const Pose *pp, int sp, int look,
                            int wag_i, int pct, int puff)
{
    const FishLook *lk = &FISH_LOOK[sp][look % FISH_LOOK_N[sp]];
    int det = details[sp];
    SpeciesDef d;
    Pose ps = *pp;

    scaled(sp, pct, &d);
    if (puff > 0) {
        d.ry = (uint8_t)(d.ry + (d.rx - d.ry) * puff / 256);
        d.rx = (uint8_t)(d.rx + 2 * puff / 256);
        d.tail_len = (uint8_t)(d.tail_len > 1 ? d.tail_len - puff / 128 : 1);
    }

    int wag = det >= 2 ? FISH_WAG[wag_i] * pct / 100 : 0;
    draw_tail(c, &ps, &d, lk, wag);

    if (det >= 2) {
        if (d.fin_kind == FIN_DORSAL) {
            draw_dorsal(c, &ps, &d, lk, det);
        } else if (d.fin_kind == FIN_SPINES) {
            draw_spines(c, &ps, &d, lk, det);
        } else if (d.fin_kind == FIN_BANNER) {
            draw_banner(c, &ps, &d, lk);
        } else {
            draw_fin(c, &ps, &d, -1, d.fin_top, lk->fin);
            draw_fin(c, &ps, &d, 1, d.fin_bottom, lk->fin);
        }
    }

    for (int u = -d.rx; u <= d.rx; u++) {
        int h = body_h(&d, u);

        if (det >= 3) {
            int nb = lk->mark == MK_SHARK ? (h * 2 + 2) / 5 : (h / 3 > 1 ? h / 3 : 1);

            strip(c, &ps, u, -h, h - nb, lk->body);
            strip(c, &ps, u, h - nb + 1, h, lk->belly);
        } else {
            strip(c, &ps, u, -h, h, lk->body);
        }
    }

    if (det >= 3)
        draw_marks(c, &ps, &d, lk, look);

    if (puff > 128 && det >= 2) {           /* spines stand out           */
        for (int a = 0; a < 12; a++) {
            int dx = sin_q8(a * 21 + 64) * (d.rx + 2) / 256;
            int dy = sin_q8(a * 21) * (d.ry + 2) / 256;

            strip(c, &ps, dx, dy, dy, COL_SPINE);
        }
    }

    if (det >= 2) {
        int ue = d.rx - d.eye_back;
        int ve = -(int)d.eye_up;
        int es = pct < 80 && d.eye_size > 1 ? 1 : d.eye_size;

        strip(c, &ps, ue, ve, ve + es - 1, COL_FISH_EYE);
        if (es >= 2) {
            strip(c, &ps, ue - 1, ve, ve + es - 1, COL_FISH_EYE);
            if (det >= 3)
                strip(c, &ps, ue + 1, ve, ve, COL_FISH_EYE_WHITE);
        }
    }
}

/* Sprites: one per kind, look, tail pose, size and puff, baked when first
 * needed and forgotten when a detail level or the art style changes */
typedef struct { int sp, look, wag_i, pct, puff, art; } FishBake;

static uint8_t     sprite_buf[SPRITE_FISH_BYTES];
static SpriteStore sprites = { sprite_buf, SPRITE_FISH_BYTES, 0 };
static uint16_t    sprite_off[SPECIES_COUNT][FISH_LOOKS_MAX][4][FISH_STAGES][PUFF_STAGES];

static void sprites_forget(void)
{
    sprite_store_clear(&sprites);
    memset(sprite_off, 0, sizeof sprite_off);
}

static void bake_fish(Canvas *c, int cx, int cy, const void *arg)
{
    const FishBake *b = arg;

    if (b->art >= 0) {
        art_draw(c, art_get(b->art), cx, cy, 1, b->pct);
        return;
    }
    Pose ps = { cx, cy, 1, 256 };
    draw_fish_shape(c, &ps, b->sp, b->look, b->wag_i, b->pct, b->puff);
}

static void draw_fish(Canvas *c, const Fish *p, int sp, int shift)
{
    int hx, hy;
    int look = p->look % FISH_LOOK_N[sp];
    int wag_i = p->kframe;
    int stage = p->kstage;
    int pct = FISH_STAGE_PCT[stage];
    int pf = p->kpuff;
    int puff = sp == SP_PUFFER ? pf * 256 / (PUFF_STAGES - 1) : 0;
    Pose ps;

    ps.cx = p->kx + shift;
    ps.cy = p->ky;
    ps.f = p->f;
    ps.s = squash_of(p);
    extent(sp, &hx, &hy);
    if (!cv_overlaps(c, ps.cx - hx, ps.cy - hy, ps.cx + hx, ps.cy + hy))
        return;

    if (art_style != ART_SHAPES) {
        int art = art_style == ART_PIXEL ? art_for_fish(sp, pf) : -1;

        if (art >= 0 && !art_get(art))
            art = -1;
        if (art >= 0)
            wag_i = 0;                      /* pixel art has one pose     */
        uint16_t *off = &sprite_off[sp][look][wag_i][stage][sp == SP_PUFFER ? pf : 0];

        if (*off == SPRITE_NOT_BAKED) {
            FishBake b = { sp, look, wag_i, pct, puff, art };

            *off = sprite_bake(&sprites, hx, hx, hy, hy, bake_fish, &b);
        }
        if (*off != SPRITE_FAILED) {
            sprite_draw(c, &sprites, *off, ps.cx, ps.cy, ps.f, ps.s);
            return;
        }
    }
    draw_fish_shape(c, &ps, sp, look, wag_i, pct, puff);
}

/* the lights of the deep, drawn after the light of the depth so the dark
 * does not dim them: the lanternfish's dots and the angler's lure */
void fish_compose_glow(Canvas *c, int shift)
{
    for (int sp = SP_LANTERN; sp <= SP_ANGLER; sp++) {
        int det = details[sp];
        const SpeciesDef *d = &SPECIES[sp];

        if (det < 2)
            continue;
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            const Fish *p = &fishes[first[sp] + i];
            int pct;
            SpeciesDef sd;
            Pose ps;

            if (!p->live)
                continue;
            ps.cx = p->kx + shift;
            ps.cy = p->ky;
            ps.f = p->f;
            ps.s = squash_of(p);
            if (!cv_overlaps(c, ps.cx - d->rx - 4, ps.cy - d->ry - 10,
                             ps.cx + d->rx + 4, ps.cy + d->ry + 4))
                continue;
            pct = FISH_STAGE_PCT[p->kstage];
            scaled(sp, pct, &sd);
            if (sp == SP_LANTERN) {
                for (int u = sd.rx - 2; u > -sd.rx + 1; u -= 2)
                    strip(c, &ps, u, body_h(&sd, u) - 1, body_h(&sd, u) - 1,
                          ((u + (int)(ticks >> 5)) & 2) ? LURE_GLOW_A : LURE_GLOW_B);
            } else {
                int lu = sd.rx + 2, lv = -sd.ry - 6;
                uint16_t col = (ticks >> 4) & 1 ? LURE_GLOW_A : LURE_GLOW_B;

                strip(c, &ps, lu, lv - 1, lv + 1, col);
                strip(c, &ps, lu - 1, lv, lv, col);
                strip(c, &ps, lu + 1, lv, lv, col);
                if (det >= 3 && ((ticks >> 4) & 1))
                    strip(c, &ps, lu, lv, lv, PIX(255, 255, 255));
            }
        }
    }
}

void fish_compose(Canvas *c, int shift)
{
    for (int sp = 0; sp < SPECIES_COUNT; sp++)
        for (int i = 0; i < FISH_SLOTS[sp]; i++) {
            const Fish *p = &fishes[first[sp] + i];

            if (p->live)
                draw_fish(c, p, sp, shift);
        }
}
