/*
 * critters.c - seahorses, moray eels, sea turtles, hermit crabs and blennies
 * (see critters.h). Portable C, integer only. Positions are in 1/256 pixel.
 *
 * Each critter keeps where it was last drawn (whole pixels, its pose and its
 * facing); when any of that changes, the box it was drawn in and the box it
 * will be drawn in are marked for redrawing, and nothing else is.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "art.h"
#include "critters.h"
#include "decor.h"
#include "fixmath.h"
#include "food.h"
#include "plants.h"
#include "render.h"
#include "sand.h"
#include "settings.h"
#include "tank.h"
#include "world.h"

/* what was drawn last: compare and mark */
typedef struct {
    int16_t x, y;
    int8_t  f;
    uint8_t pose;
    uint8_t shown;
} Drawn;

static uint32_t rng_state = 11;
static int      art_pixel;

static uint32_t rnd(void)
{
    return rng_next(&rng_state);
}

static int rnd_range(int lo, int hi)
{
    return rng_range(&rng_state, lo, hi);
}

void critters_reseed(uint32_t seed)
{
    rng_state = seed ? seed * CRITTER_SEED_MUL | 1u : 11;
}

/* mark the old and the new box if anything about the drawing changed */
static void redraw(Drawn *k, int x, int y, int f, int pose, int shown,
                   int hx, int up, int down)
{
    if (k->shown == shown && k->x == x && k->y == y && k->f == f
        && k->pose == pose)
        return;
    if (k->shown)
        rd_dirty_world(k->x - hx, k->y - up, 2 * hx + 1, up + down + 1);
    if (shown)
        rd_dirty_world(x - hx, y - up, 2 * hx + 1, up + down + 1);
    k->x = (int16_t)x;
    k->y = (int16_t)y;
    k->f = (int8_t)f;
    k->pose = (uint8_t)pose;
    k->shown = (uint8_t)shown;
}

static void hide(Drawn *k, int hx, int up, int down)
{
    redraw(k, k->x, k->y, k->f, k->pose, 0, hx, up, down);
}

/* shaded ellipse: lit on top, shaded below */
static void blob(Canvas *c, int cx, int cy, int rx, int ry, const DecorPal *p)
{
    cv_ellipse(c, cx, cy, rx, ry, p->lo);
    cv_ellipse(c, cx, cy - (ry > 2), rx - (rx > 2), ry - (ry > 2), p->col);
    if (rx > 3 && ry > 2)
        cv_ellipse(c, cx - rx / 4, cy - ry / 2, rx / 2, ry / 3, p->hi);
}

/* ===================================================================== */
/*  Seahorses                                                             */
/* ===================================================================== */
typedef struct {
    int32_t  x, y;
    int16_t  item;          /* the stem it holds or heads for, -1 none    */
    uint8_t  frac;          /* how far up the stem                        */
    uint8_t  holding;
    uint16_t timer;
    int8_t   f;
    uint8_t  look;
    uint8_t  live;
    Drawn    k;
} Horse;

static Horse horses[SEAHORSE_MAX];

static void horse_pick(Horse *h)
{
    h->item = (int16_t)plants_pick_stem(rnd());
    h->frac = (uint8_t)rnd_range(70, 200);
    h->holding = 0;
    if (h->item < 0) {                      /* no stems: hover over sand  */
        h->timer = (uint16_t)rnd_range(HORSE_HOLD_MIN, HORSE_HOLD_MAX);
        h->holding = 1;
    }
}

static void horse_place(Horse *h)
{
    int x, y;

    horse_pick(h);
    if (h->item >= 0 && plants_stem_at(h->item, h->frac, &x, &y)) {
        h->x = (int32_t)x << 8;
        h->y = (int32_t)y << 8;
        h->holding = 1;
        h->timer = (uint16_t)rnd_range(HORSE_HOLD_MIN, HORSE_HOLD_MAX);
    } else {
        x = rnd_range(0, WORLD_W - 1);
        h->x = (int32_t)x << 8;
        h->y = (int32_t)(tank_sand_top(x) - 30) << 8;
    }
    h->f = rnd() & 1 ? 1 : -1;
}

static void horse_update(Horse *h, uint32_t tick)
{
    int x, y;

    if (h->holding) {
        if (h->item >= 0 && plants_stem_at(h->item, h->frac, &x, &y)) {
            h->x = (int32_t)(x + 2 * h->f) << 8;
            h->y = (int32_t)y << 8;
        } else if (h->item >= 0) {
            horse_pick(h);                  /* the stem has gone          */
        } else if ((tick & 31) == 0) {
            h->y += (tick & 64) ? 256 : -256;   /* a slow bob             */
        }
        if (h->timer && --h->timer == 0)
            horse_pick(h);
        return;
    }
    if (h->item < 0 || !plants_stem_at(h->item, h->frac, &x, &y)) {
        horse_pick(h);
        return;
    }
    int dx = wrap_dx((int)(h->x >> 8), x + 2 * h->f);
    int dy = y - (int)(h->y >> 8);

    if (iabs(dx) <= 1 && iabs(dy) <= 1) {
        h->holding = 1;
        h->timer = (uint16_t)rnd_range(HORSE_HOLD_MIN, HORSE_HOLD_MAX);
        return;
    }
    if (dx)
        h->f = dx > 0 ? 1 : -1;
    h->x = wrap_x256(h->x + (dx > 0 ? HORSE_SPEED : dx < 0 ? -HORSE_SPEED : 0));
    h->y += dy > 0 ? HORSE_SPEED : dy < 0 ? -HORSE_SPEED : 0;
}

static void draw_horse(Canvas *c, const Horse *h, int shift)
{
    int x = h->k.x + shift, y = h->k.y, f = h->k.f;
    const DecorPal *p = &HORSE_PAL[h->look % 3];

    if (!cv_overlaps(c, x - HORSE_BOX_HX, y - HORSE_BOX_UP, x + HORSE_BOX_HX,
                     y + HORSE_BOX_DOWN))
        return;
    if (art_pixel && h->look == 0) {
        art_draw(c, art_get(ART_SEAHORSE), x, y, f, 100);
        return;
    }
    /* tail: a curl below */
    for (int i = 0; i < 7; i++)
        cv_ellipse(c, x - f * (i / 2), y + 5 + i, 2 - i / 4, 1, p->col);
    cv_ellipse(c, x - f * 4, y + 12, 2, 2, p->lo);
    cv_pixel(c, x - f * 4, y + 12, p->col);
    /* belly and chest */
    blob(c, x, y, 4, 6, p);
    for (int r = -4; r <= 4; r += 2)
        cv_pixel(c, x - f * 3, y + r, p->lo);
    /* back fin */
    cv_vline(c, x - f * 5, y - 1, 3, p->hi);
    /* neck and head, the snout pointing forward */
    blob(c, x + f, y - 8, 3, 3, p);
    cv_hline(c, f > 0 ? x + 3 : x - 7, y - 8, 5, p->col);
    cv_hline(c, f > 0 ? x + 3 : x - 7, y - 7, 5, p->lo);
    cv_pixel(c, x, y - 12, p->lo);          /* coronet                     */
    cv_pixel(c, x + 2 * f, y - 9, COL_FISH_EYE);
}

/* ===================================================================== */
/*  Moray eels                                                            */
/* ===================================================================== */
enum { EEL_HIDE, EEL_LOOK, EEL_LUNGE, EEL_FEED };

typedef struct {
    int16_t  hx, hy;        /* the hole                                   */
    int8_t   dir;           /* the way out                                */
    uint8_t  has_home;
    uint8_t  mode;
    uint16_t timer;
    int16_t  out;           /* how far out now, 1/4 pixel                 */
    int16_t  want;          /* how far out it wants to be, 1/4 pixel      */
    uint8_t  ph;            /* wave phase                                 */
    uint8_t  look;
    uint8_t  live;
    int16_t  food;          /* the flake it is after                      */
    Drawn    k;
} Eel;

static Eel eels[EEL_MAX];

static void eel_home(Eel *e, int n)
{
    int x, y, d;

    hide(&e->k, EEL_BOX_HX, EEL_BOX_HY, EEL_BOX_HY);
    e->has_home = (uint8_t)decor_eel_home(n, &x, &y, &d);
    if (e->has_home) {
        e->hx = (int16_t)x;
        e->hy = (int16_t)y;
        e->dir = (int8_t)(d < 0 ? -1 : 1);
    }
    e->out = e->want = 0;
    e->mode = EEL_HIDE;
    e->timer = (uint16_t)rnd_range(EEL_HIDE_MIN / 3, EEL_HIDE_MAX);
}

static void eel_update(Eel *e, uint32_t tick)
{
    if (!e->has_home) {
        hide(&e->k, EEL_BOX_HX, EEL_BOX_HY, EEL_BOX_HY);
        return;
    }
    /* food in front of the hole brings it out */
    if (e->mode != EEL_FEED && (tick & 7) == 0) {
        int fx, fy;
        int i = food_nearest(e->hx + e->dir * EEL_OUT_MAX / 2, e->hy,
                             EEL_OUT_MAX / 2 + 6, -1, &fx, &fy);

        if (i >= 0 && wrap_dx(e->hx, fx) * e->dir > 0) {
            e->mode = EEL_FEED;
            e->food = (int16_t)i;
            e->want = (int16_t)(4 * clamp(iabs(wrap_dx(e->hx, fx)), 8, EEL_OUT_MAX));
            e->timer = 90;
        }
    }
    if (e->timer && --e->timer == 0) {
        switch (e->mode) {
        case EEL_HIDE:
            e->mode = rnd() % EEL_LUNGE_ODDS == 0 ? EEL_LUNGE : EEL_LOOK;
            e->want = (int16_t)(4 * (e->mode == EEL_LUNGE ? EEL_OUT_MAX
                                     : rnd_range(EEL_LOOK_OUT / 2, EEL_LOOK_OUT)));
            e->timer = (uint16_t)(e->mode == EEL_LUNGE ? 40
                                  : rnd_range(EEL_LOOK_MIN, EEL_LOOK_MAX));
            break;
        case EEL_FEED: {
            int fx, fy;
            int i = food_nearest(e->hx + e->dir * e->out / 4, e->hy, 12, -1, &fx, &fy);

            if (i >= 0)
                food_eat(i);
        }   /* fall through: back in */
        default:
            e->mode = EEL_HIDE;
            e->want = 0;
            e->timer = (uint16_t)rnd_range(EEL_HIDE_MIN, EEL_HIDE_MAX);
            break;
        }
    }
    int step = e->mode == EEL_LUNGE || e->mode == EEL_FEED ? 8 : 2;

    if (e->out < e->want)
        e->out = (int16_t)(e->out + step > e->want ? e->want : e->out + step);
    else if (e->out > e->want)
        e->out = (int16_t)(e->out - 3 < e->want ? e->want : e->out - 3);
    if (e->out > 0 && (tick & 3) == 0)
        e->ph += 9;
    int mouth = e->mode == EEL_LOOK ? ((tick >> 5) & 1) : e->mode != EEL_HIDE;

    redraw(&e->k, e->hx, e->hy, e->dir,
           (uint8_t)((e->out / 4) * 4 + (e->ph >> 6) + (mouth ? 128 : 0)) & 0xFF,
           e->out > 0, EEL_BOX_HX, EEL_BOX_HY, EEL_BOX_HY);
}

static void draw_eel(Canvas *c, const Eel *e, int shift)
{
    int hx = e->hx + shift, hy = e->hy, d = e->dir;
    int out = e->out / 4;
    const DecorPal *p = &EEL_PAL[e->look % 2];

    if (out <= 0 || !cv_overlaps(c, hx - EEL_BOX_HX, hy - EEL_BOX_HY,
                                 hx + EEL_BOX_HX, hy + EEL_BOX_HY))
        return;
    int hx_end = 0, hy_end = 0;

    for (int s = 0; s <= out; s++) {
        int amp = s * 4 / (EEL_OUT_MAX / 2 + 1);
        int y = hy + (sin_q8(e->ph + s * 7) * amp >> 8);
        int x = hx + d * s;
        int th = EEL_THICK - (s < 4 ? (4 - s) / 2 : 0);

        cv_vline(c, x, y - th, 2 * th + 1, p->col);
        cv_pixel(c, x, y - th, p->hi);
        cv_pixel(c, x, y - th + 1, p->hi);
        cv_pixel(c, x, y + th, p->lo);
        if (((s * 7) % 11) == 3)
            cv_pixel(c, x, y - 1 + (s & 1) * 2, COL_EEL_SPOT);
        hx_end = x;
        hy_end = y;
    }
    /* the head: a little bigger, an eye and the mouth */
    blob(c, hx_end - d, hy_end, 5, EEL_THICK + 1, p);
    cv_pixel(c, hx_end, hy_end - 3, COL_FISH_EYE_WHITE);
    cv_pixel(c, hx_end + d, hy_end - 3, COL_FISH_EYE);
    if (e->k.pose & 128)
        cv_hline(c, d > 0 ? hx_end - 3 : hx_end, hy_end + 1, 4, COL_EEL_MOUTH);
    else
        cv_hline(c, d > 0 ? hx_end - 3 : hx_end, hy_end + 1, 4, p->lo);
}

/* ===================================================================== */
/*  Sea turtles                                                           */
/* ===================================================================== */
typedef struct {
    int32_t  x, y;
    int16_t  vx;
    int16_t  ty;            /* the depth it heads for                     */
    uint16_t timer;
    uint8_t  frame, ft;
    uint8_t  breathe;       /* on its way up                              */
    uint8_t  floor;         /* gliding down to brush the sea floor        */
    uint8_t  brushing;      /* and touching it now                        */
    uint8_t  live;
    Drawn    k;
} Turtle;

static Turtle turtles[TURTLE_MAX];

static void turtle_plan(Turtle *t)
{
    int sp = rnd_range(TURTLE_SPEED_MIN, TURTLE_SPEED_MAX);

    if (rnd() % 4 == 0)
        t->vx = (int16_t)(t->vx > 0 ? -sp : sp);
    else
        t->vx = (int16_t)(t->vx < 0 ? -sp : sp);
    t->breathe = rnd() % TURTLE_BREATHE_ODDS == 0;
    t->floor = !t->breathe && rnd() % TURTLE_FLOOR_ODDS == 0;
    t->brushing = 0;
    t->ty = (int16_t)(t->breathe ? SURFACE_Y + 14 : rnd_range(TURTLE_Y_MIN, TURTLE_Y_MAX));
    t->timer = (uint16_t)rnd_range(300, 900);
    if (t->floor)
        t->timer = (uint16_t)rnd_range(1500, 2400);     /* a long glide */
}

static void turtle_place(Turtle *t)
{
    t->x = (int32_t)rnd_range(0, WORLD_W - 1) << 8;
    t->y = (int32_t)rnd_range(TURTLE_Y_MIN, TURTLE_Y_MAX) << 8;
    t->vx = (int16_t)(rnd() & 1 ? TURTLE_SPEED_MIN : -TURTLE_SPEED_MIN);
    turtle_plan(t);
}

static void turtle_update(Turtle *t)
{
    int y = (int)(t->y >> 8);

    t->x = wrap_x256(t->x + t->vx);
    if (t->floor) {                         /* follow the floor down      */
        int xi = (int)(t->x >> 8);
        int top = tank_sand_top(xi);

        t->ty = (int16_t)(top - TURTLE_FLOOR_UP);
        if (top > SAND_BASE_Y + 30)
            t->ty = TURTLE_Y_MAX;           /* not down into the trench  */
        else if (iabs(y - t->ty) <= 2) {
            int behind = xi - (t->vx > 0 ? 1 : -1) * 8;

            if (!t->brushing)               /* the first touch: a puff    */
                sand_puff(xi, top, 10, 2);
            else if (t->timer % TURTLE_PUFF_TICKS == 0)
                sand_puff(behind, tank_sand_top(behind), 3, 1);
            t->brushing = 1;
        }
    }
    if (y < t->ty - 1)
        t->y += 48;
    else if (y > t->ty + 1)
        t->y -= t->breathe ? 80 : 48;
    else if (t->breathe) {
        t->breathe = 0;                     /* a breath, and down again   */
        tank_ripple((int)(t->x >> 8));
        t->ty = (int16_t)rnd_range(TURTLE_Y_MIN, TURTLE_Y_MAX);
    }
    if (++t->ft >= TURTLE_FRAME_TICKS) {
        t->ft = 0;
        t->frame = (uint8_t)((t->frame + 1) % TURTLE_FRAMES);
    }
    if (t->timer && --t->timer == 0)
        turtle_plan(t);
}

static void draw_turtle(Canvas *c, const Turtle *t, int shift)
{
    int x = t->k.x + shift, y = t->k.y, f = t->k.f, fr = t->k.pose;

    if (!cv_overlaps(c, x - TURTLE_BOX_HX, y - TURTLE_BOX_HY, x + TURTLE_BOX_HX,
                     y + TURTLE_BOX_HY))
        return;
    if (art_pixel) {
        art_draw(c, art_get(fr < TURTLE_FRAMES / 2 ? ART_TURTLE_A : ART_TURTLE_B),
                 x, y, f, 100);
        return;
    }
    /* flippers: front pair beats, back pair trails */
    int up = fr < TURTLE_FRAMES / 2;

    cv_line(c, x + f * 6, y - 2, x + f * 14, up ? y - 12 : y + 10, TURTLE_SKIN);
    cv_line(c, x + f * 7, y - 2, x + f * 15, up ? y - 11 : y + 11, TURTLE_SKIN);
    cv_line(c, x + f * 5, y - 1, x + f * 12, up ? y - 11 : y + 10, TURTLE_SKIN_LO);
    cv_line(c, x - f * 9, y + 3, x - f * 15, up ? y + 8 : y - 4, TURTLE_SKIN);
    /* head */
    cv_ellipse(c, x + f * 17, y - 1, 4, 3, TURTLE_SKIN);
    cv_pixel(c, x + f * 19, y - 2, COL_FISH_EYE);
    /* shell */
    blob(c, x, y, 13, 7, &TURTLE_SHELL);
    for (int i = -1; i <= 1; i++)
        cv_ellipse(c, x + i * 6, y - 1, 2, 2, TURTLE_PLATE);
}

int critters_turtle_pos(int i, int *x, int *y)
{
    if (i < 0 || i >= TURTLE_MAX || !turtles[i].live)
        return 0;
    *x = (int)(turtles[i].x >> 8);
    *y = (int)(turtles[i].y >> 8);
    return 1;
}

/* ===================================================================== */
/*  Hermit crabs                                                          */
/* ===================================================================== */
typedef struct {
    int32_t  x;
    int16_t  vx;
    uint16_t timer;
    uint16_t hidden;        /* ticks left inside the shell                */
    uint8_t  frame, ft;
    uint8_t  look;
    uint8_t  live;
    int8_t   f;
    Drawn    k;
} Crab;

static Crab crabs[CRAB_MAX];

static void crab_plan(Crab *k)
{
    if (rnd_range(0, 99) < CRAB_REST_PERCENT)
        k->vx = 0;
    else {
        k->f = rnd() % 3 == 0 ? (int8_t)-k->f : k->f;
        k->vx = (int16_t)(k->f * rnd_range(CRAB_SPEED_MIN, CRAB_SPEED_MAX));
    }
    k->timer = (uint16_t)rnd_range(CRAB_PLAN_MIN, CRAB_PLAN_MAX);
}

static void crab_update(Crab *k)
{
    if (k->hidden) {
        k->hidden--;
    } else {
        int fx, fy, xi = (int)(k->x >> 8);
        int i = food_nearest(xi, tank_sand_top(xi), 90, 1, &fx, &fy);

        if (i >= 0) {
            int d = wrap_dx(xi, fx);

            if (iabs(d) <= 3) {
                food_eat(i);
                k->vx = 0;
            } else {
                k->f = d > 0 ? 1 : -1;
                k->vx = (int16_t)(k->f * CRAWL_SEEK_SPEED);
            }
        }
        int was = (int)(k->x >> 8) / CRAB_TRACK_PX;

        k->x = wrap_x256(k->x + k->vx);
        if (k->vx && (int)(k->x >> 8) / CRAB_TRACK_PX != was)
            sand_track((int)(k->x >> 8) - k->f * 4, TRACK_FEET);
        if (k->vx && ++k->ft >= CRAB_FRAME_TICKS) {
            k->ft = 0;
            k->frame ^= 1;
        }
        if (k->timer && --k->timer == 0)
            crab_plan(k);
    }
}

static void draw_crab(Canvas *c, const Crab *k, int shift)
{
    int x = k->k.x + shift, y = k->k.y, f = k->k.f;
    int hidden = k->k.pose & 2, fr = k->k.pose & 1;
    const DecorPal *sh = &CRAB_SHELL_PAL[k->look % 3];

    if (!cv_overlaps(c, x - CRAB_BOX_HX, y - CRAB_BOX_H, x + CRAB_BOX_HX, y))
        return;
    if (art_pixel && !hidden && k->look == 0) {
        art_draw(c, art_get(ART_CRAB), x, y - 8, f, 100);
        return;
    }
    if (!hidden) {
        /* legs, body, claw and eyes on stalks, in front of the shell */
        for (int l = 0; l < 3; l++) {
            int lx = x + f * (3 + 2 * l);

            cv_line(c, lx, y - 4, lx + f * ((l + fr) & 1 ? 2 : 0), y, CRAB_BODY_LO);
        }
        cv_ellipse(c, x + f * 5, y - 5, 4, 2, CRAB_BODY);
        cv_ellipse(c, x + f * 10, y - 5 - fr, 2, 2, CRAB_BODY);
        cv_vline(c, x + f * 6, y - 10, 4, CRAB_BODY);
        cv_vline(c, x + f * 8, y - 10, 4, CRAB_BODY);
        cv_pixel(c, x + f * 6, y - 11, CRAB_EYE);
        cv_pixel(c, x + f * 8, y - 11, CRAB_EYE);
    }
    /* the shell: a spiral cone */
    blob(c, x - f * 2, y - 7, 7, 6, sh);
    cv_ellipse(c, x - f * 2, y - 8, 3, 3, sh->lo);
    cv_ellipse(c, x - f * 2, y - 8, 1, 1, sh->col);
    cv_line(c, x - f * 8, y - 3, x - f * 11, y - 1, sh->lo);
}

/* ===================================================================== */
/*  Blennies                                                              */
/* ===================================================================== */
typedef struct {
    int16_t  x, y;          /* where it sits                              */
    int16_t  fx, fy;        /* hop from                                   */
    int16_t  tx, ty;        /* hop to                                     */
    uint16_t timer;
    uint8_t  hop;           /* ticks into a hop, 0 sitting                */
    uint8_t  look;
    uint8_t  live;
    int8_t   f;
    Drawn    k;
} Blenny;

static Blenny blennies[BLENNY_MAX];

static void blenny_sit_somewhere(Blenny *b)
{
    int n = decor_perch_count(), x, y;

    if (n == 0) {
        x = rnd_range(0, WORLD_W - 1);
        y = tank_sand_top(x);
    } else {
        decor_perch((int)(rnd() % (uint32_t)n), &x, &y);
        x += rnd_range(-4, 4);
    }
    b->x = (int16_t)wrap_x(x);
    b->y = (int16_t)y;
    b->hop = 0;
    b->timer = (uint16_t)rnd_range(BLENNY_SIT_MIN, BLENNY_SIT_MAX);
}

static void blenny_update(Blenny *b)
{
    if (b->hop) {
        int t = ++b->hop;
        int dx = wrap_dx(b->fx, b->tx);

        b->x = (int16_t)wrap_x(b->fx + dx * t / BLENNY_HOP_TICKS);
        b->y = (int16_t)(b->fy + (b->ty - b->fy) * t / BLENNY_HOP_TICKS
                         - BLENNY_HOP_H * 4 * t * (BLENNY_HOP_TICKS - t)
                           / (BLENNY_HOP_TICKS * BLENNY_HOP_TICKS));
        if (t >= BLENNY_HOP_TICKS) {
            b->hop = 0;
            b->x = b->tx;
            b->y = b->ty;
            if (b->y >= tank_sand_top(b->x) - 1) {  /* landed on the sand */
                sand_track(b->x, TRACK_SCUFF);
                sand_puff(b->x, b->y, 2, 1);
            }
            b->timer = (uint16_t)rnd_range(BLENNY_SIT_MIN, BLENNY_SIT_MAX);
        }
        return;
    }
    if (b->timer == 30 || b->timer == 90)
        b->f = (int8_t)-b->f;               /* looks about                */
    if (b->timer && --b->timer)
        return;
    /* hop to a perch not too far off, or down onto the sand near by, or
     * look the other way */
    int n = decor_perch_count(), x, y;

    if (rnd() % BLENNY_SAND_ODDS == 0) {
        x = wrap_x(b->x + (rnd() & 1 ? 1 : -1) * rnd_range(12, 30));
        b->fx = b->x;
        b->fy = b->y;
        b->tx = (int16_t)x;
        b->ty = (int16_t)tank_sand_top(x);
        b->f = wrap_dx(b->x, x) > 0 ? 1 : -1;
        b->hop = 1;
        if (b->fy >= tank_sand_top(b->fx) - 1)
            sand_track(b->fx, TRACK_SCUFF);     /* pushed off the sand  */
        return;
    }

    for (int tries = 0; tries < 6 && n; tries++) {
        decor_perch((int)(rnd() % (uint32_t)n), &x, &y);
        x += rnd_range(-4, 4);
        int d = wrap_dx(b->x, x);

        if (iabs(d) > 6 && iabs(d) < BLENNY_HOP_RANGE) {
            b->fx = b->x;
            b->fy = b->y;
            b->tx = (int16_t)wrap_x(x);
            b->ty = (int16_t)y;
            b->f = d > 0 ? 1 : -1;
            b->hop = 1;
            return;
        }
    }
    b->timer = (uint16_t)rnd_range(BLENNY_SIT_MIN, BLENNY_SIT_MAX);
}

static void draw_blenny(Canvas *c, const Blenny *b, int shift)
{
    int x = b->k.x + shift, y = b->k.y, f = b->k.f;
    const DecorPal *p = &BLENNY_PAL[b->look % 3];

    if (!cv_overlaps(c, x - BLENNY_BOX_HX, y - BLENNY_BOX_UP, x + BLENNY_BOX_HX,
                     y + BLENNY_BOX_DOWN))
        return;
    /* a long low body that rests on its fins, a blunt head held up */
    cv_line(c, x - f * 8, y - 4, x - f * 5, y - 2, p->lo);      /* tail   */
    cv_line(c, x - f * 8, y - 1, x - f * 5, y - 2, p->lo);
    cv_ellipse(c, x, y - 2, 6, 2, p->col);
    cv_hline(c, x - 5, y - 4, 11, p->hi);
    cv_hline(c, x - 4, y, 9, p->lo);
    cv_ellipse(c, x + f * 5, y - 4, 2, 2, p->col);
    cv_pixel(c, x + f * 6, y - 5, COL_BLENNY_EYE);
    cv_pixel(c, x + f * 6, y - 7, p->lo);                       /* cirri  */
    cv_pixel(c, x + f * 4, y - 7, p->lo);
    cv_pixel(c, x + f * 3, y + 1, p->lo);                       /* fin    */
}

/* ===================================================================== */
/*  All of them                                                           */
/* ===================================================================== */
void critters_layout_changed(void)
{
    for (int i = 0; i < SEAHORSE_MAX; i++)
        if (horses[i].live)
            horse_pick(&horses[i]);
    for (int i = 0; i < EEL_MAX; i++)
        if (eels[i].live)
            eel_home(&eels[i], i);
    for (int i = 0; i < BLENNY_MAX; i++)
        if (blennies[i].live)
            blenny_sit_somewhere(&blennies[i]);
}

void critters_apply_settings(void)
{
    int want[5] = {
        settings_count(ROW_SEAHORSE), settings_count(ROW_EEL),
        settings_count(ROW_TURTLE), settings_count(ROW_CRAB),
        settings_count(ROW_BLENNY)
    };
    int pixel = settings_count(ROW_ART) == ART_PIXEL;

    if (pixel != art_pixel) {
        art_pixel = pixel;
        rd_dirty_all();
    }
    for (int i = 0; i < SEAHORSE_MAX; i++) {
        Horse *h = &horses[i];
        int on = i < want[0];

        if (on && !h->live) {
            h->look = (uint8_t)(i % 3);
            horse_place(h);
        } else if (!on && h->live)
            hide(&h->k, HORSE_BOX_HX, HORSE_BOX_UP, HORSE_BOX_DOWN);
        h->live = (uint8_t)on;
    }
    for (int i = 0; i < EEL_MAX; i++) {
        Eel *e = &eels[i];
        int on = i < want[1];

        if (on && !e->live) {
            e->look = (uint8_t)i;
            eel_home(e, i);
        } else if (!on && e->live)
            hide(&e->k, EEL_BOX_HX, EEL_BOX_HY, EEL_BOX_HY);
        e->live = (uint8_t)on;
    }
    for (int i = 0; i < TURTLE_MAX; i++) {
        Turtle *t = &turtles[i];
        int on = i < want[2];

        if (on && !t->live)
            turtle_place(t);
        else if (!on && t->live)
            hide(&t->k, TURTLE_BOX_HX, TURTLE_BOX_HY, TURTLE_BOX_HY);
        t->live = (uint8_t)on;
    }
    for (int i = 0; i < CRAB_MAX; i++) {
        Crab *k = &crabs[i];
        int on = i < want[3];

        if (on && !k->live) {
            k->x = (int32_t)rnd_range(0, WORLD_W - 1) << 8;
            k->f = rnd() & 1 ? 1 : -1;
            k->look = (uint8_t)(i % 3);
            k->hidden = 0;
            crab_plan(k);
        } else if (!on && k->live)
            hide(&k->k, CRAB_BOX_HX, CRAB_BOX_H, 1);
        k->live = (uint8_t)on;
    }
    for (int i = 0; i < BLENNY_MAX; i++) {
        Blenny *b = &blennies[i];
        int on = i < want[4];

        if (on && !b->live) {
            b->look = (uint8_t)(i % 3);
            b->f = rnd() & 1 ? 1 : -1;
            blenny_sit_somewhere(b);
        } else if (!on && b->live)
            hide(&b->k, BLENNY_BOX_HX, BLENNY_BOX_UP, BLENNY_BOX_DOWN);
        b->live = (uint8_t)on;
    }
}

void critters_update(uint32_t tick)
{
    for (int i = 0; i < SEAHORSE_MAX; i++) {
        Horse *h = &horses[i];

        if (!h->live)
            continue;
        horse_update(h, tick);
        redraw(&h->k, (int)(h->x >> 8), (int)(h->y >> 8), h->f, 0, 1,
               HORSE_BOX_HX, HORSE_BOX_UP, HORSE_BOX_DOWN);
    }
    for (int i = 0; i < EEL_MAX; i++)
        if (eels[i].live)
            eel_update(&eels[i], tick);
    for (int i = 0; i < TURTLE_MAX; i++) {
        Turtle *t = &turtles[i];

        if (!t->live)
            continue;
        turtle_update(t);
        redraw(&t->k, (int)(t->x >> 8), (int)(t->y >> 8), t->vx < 0 ? -1 : 1,
               t->frame, 1, TURTLE_BOX_HX, TURTLE_BOX_HY, TURTLE_BOX_HY);
    }
    for (int i = 0; i < CRAB_MAX; i++) {
        Crab *k = &crabs[i];

        if (!k->live)
            continue;
        crab_update(k);
        int xi = (int)(k->x >> 8);

        redraw(&k->k, xi, tank_sand_top(xi) + 1, k->f,
               k->frame | (k->hidden ? 2 : 0), 1, CRAB_BOX_HX, CRAB_BOX_H, 1);
    }
    for (int i = 0; i < BLENNY_MAX; i++) {
        Blenny *b = &blennies[i];

        if (!b->live)
            continue;
        blenny_update(b);
        redraw(&b->k, b->x, b->y, b->f, 0, 1, BLENNY_BOX_HX, BLENNY_BOX_UP,
               BLENNY_BOX_DOWN);
    }
}

void critters_compose(Canvas *c, int shift, int layer)
{
    if (layer == LAYER_FRONT) {
        for (int i = 0; i < TURTLE_MAX; i++)
            if (turtles[i].live && turtles[i].k.shown)
                draw_turtle(c, &turtles[i], shift);
        return;
    }
    for (int i = 0; i < EEL_MAX; i++)
        if (eels[i].live && eels[i].k.shown)
            draw_eel(c, &eels[i], shift);
    for (int i = 0; i < CRAB_MAX; i++)
        if (crabs[i].live && crabs[i].k.shown)
            draw_crab(c, &crabs[i], shift);
    for (int i = 0; i < BLENNY_MAX; i++)
        if (blennies[i].live && blennies[i].k.shown)
            draw_blenny(c, &blennies[i], shift);
    for (int i = 0; i < SEAHORSE_MAX; i++)
        if (horses[i].live && horses[i].k.shown)
            draw_horse(c, &horses[i], shift);
}

void critters_startle(int x, int y, int radius)
{
    for (int i = 0; i < CRAB_MAX; i++) {
        Crab *k = &crabs[i];

        if (k->live && iabs(wrap_dx(x, (int)(k->x >> 8))) < radius)
            k->hidden = CRAB_HIDE_TICKS;
    }
    for (int i = 0; i < EEL_MAX; i++) {
        Eel *e = &eels[i];

        if (e->live && e->has_home && iabs(wrap_dx(x, e->hx)) < radius
            && iabs(y - e->hy) < radius) {
            e->mode = EEL_HIDE;
            e->want = 0;
            e->out = (int16_t)(e->out / 2);
            e->timer = (uint16_t)EEL_HIDE_MAX;
        }
    }
    for (int i = 0; i < BLENNY_MAX; i++) {
        Blenny *b = &blennies[i];

        if (b->live && !b->hop && iabs(wrap_dx(x, b->x)) < radius)
            b->timer = 1;                   /* off it hops                */
    }
    for (int i = 0; i < SEAHORSE_MAX; i++) {
        Horse *h = &horses[i];

        if (h->live && h->holding && h->item >= 0
            && iabs(wrap_dx(x, (int)(h->x >> 8))) < radius)
            h->timer = 1;                   /* lets go                    */
    }
}
