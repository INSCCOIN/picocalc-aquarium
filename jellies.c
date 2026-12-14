/*
 * jellies.c - the jellyfish (see jellies.h). Portable C, integer only.
 *
 * A jellyfish has a position in 1/256 pixel (x, and y of the base of its
 * bell), a slow sideways speed and a plan that lasts several seconds: drift
 * one way, or hold still, and a depth to hover at. Its pulse is a phase that
 * counts ticks; the picture of the pulse (bell width, height and lift) comes
 * from a table. It marks its old and new boxes for redrawing only when its
 * whole pixel position or its picture changed.
 *
 * The detail level adds tentacles (2), then a glowing rim, a lighter top and
 * a darker inner patch (3).
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "jellies.h"
#include "light.h"
#include "world.h"
#include "render.h"
#include "settings.h"
#include "sprite.h"

typedef struct {
    int32_t  x, y;          /* world x, and y of the base of the bell      */
    int16_t  vx;            /* sideways speed, 1/256 pixel a tick          */
    int16_t  ty;            /* depth it is drifting to, pixels             */
    uint16_t timer;         /* ticks until the next plan                   */
    uint16_t phase;         /* position in the pulse, in ticks             */
    uint8_t  live;
    int16_t  kx, ky;        /* where it was last drawn, whole pixels       */
    uint8_t  kframe;        /* and with which picture                      */
} Jelly;

static Jelly    jellies[JELLY_MAX];
static int      detail = -1;
static uint32_t rng_state = 11;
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

void jellies_reseed(uint32_t seed)
{
    rng_state = seed ? seed * JELLY_SEED_MUL | 1u : 11;
}

static int frame_of(const Jelly *j)
{
    return (j->phase % JELLY_PULSE_TICKS) / JELLY_FRAME_TICKS;
}

/* where the base of the bell is drawn: its depth and the lift of the pulse */
static int base_y(const Jelly *j, int frame)
{
    return (int)(j->y >> 8) + JELLY_PULSE[frame][2];
}

static void mark_box(int xi, int yi)
{
    rd_dirty_world(xi - JELLY_BOX_HX, yi - JELLY_BOX_UP,
                  2 * JELLY_BOX_HX + 1, JELLY_BOX_UP + JELLY_BOX_DOWN);
}

/* ===================================================================== */
/*  Plans and settings                                                    */
/* ===================================================================== */
static void new_plan(Jelly *j)
{
    j->timer = (uint16_t)rnd_range(JELLY_PLAN_MIN, JELLY_PLAN_MAX);
    j->ty = (int16_t)rnd_range(JELLY_Y_MIN, JELLY_Y_MAX);
    if ((int)(rnd() % 100u) < JELLY_REST_PERCENT)
        j->vx = 0;
    else
        j->vx = (int16_t)((rnd() & 1 ? 1 : -1) *
                          rnd_range(JELLY_SPEED_MIN, JELLY_SPEED_MAX));
}

static void spawn(Jelly *j)
{
    int frame;

    j->x = (int32_t)rnd_range(0, WORLD_W - 1) * 256;
    j->y = (int32_t)rnd_range(JELLY_Y_MIN, JELLY_Y_MAX) * 256;
    j->phase = (uint16_t)rnd_range(0, JELLY_PULSE_TICKS - 1);
    new_plan(j);
    j->live = 1;
    frame = frame_of(j);
    j->kx = (int16_t)(j->x >> 8);
    j->ky = (int16_t)base_y(j, frame);
    j->kframe = (uint8_t)frame;
    mark_box(j->kx, j->ky);
}

void jellies_apply_settings(void)
{
    int n = settings_count(ROW_JELLY);
    int det = settings_detail(ROW_JELLY);

    if (det != detail) {
        for (int i = 0; i < JELLY_MAX; i++)
            if (jellies[i].live)
                mark_box(jellies[i].kx, jellies[i].ky);
        detail = det;
        sprites_forget();
    }
    for (int i = 0; i < JELLY_MAX; i++) {
        Jelly *j = &jellies[i];

        if (i < n && !j->live) {
            spawn(j);
        } else if (i >= n && j->live) {
            mark_box(j->kx, j->ky);
            j->live = 0;
        }
    }
}

/* ===================================================================== */
/*  One tick                                                              */
/* ===================================================================== */
void jellies_update(void)
{
    for (int i = 0; i < JELLY_MAX; i++) {
        Jelly *j = &jellies[i];
        int xi, yi, frame, want;

        if (!j->live)
            continue;
        if (j->timer > 0)
            j->timer--;
        if (j->timer == 0)
            new_plan(j);

        j->phase = (uint16_t)((j->phase + 1) % JELLY_PULSE_TICKS);
        j->x = wrap_x256(j->x + j->vx);
        want = clamp((int)(((int32_t)j->ty * 256 - j->y) >> 5), -JELLY_VY_MAX,
                     JELLY_VY_MAX);
        j->y += want;

        xi = (int)(j->x >> 8);
        frame = frame_of(j);
        yi = base_y(j, frame);
        if (xi != j->kx || yi != j->ky || frame != j->kframe) {
            mark_box(j->kx, j->ky);
            mark_box(xi, yi);
            j->kx = (int16_t)xi;
            j->ky = (int16_t)yi;
            j->kframe = (uint8_t)frame;
        }
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
static void draw_jelly_at(Canvas *c, int cx, int by, int frame, int look,
                          int glow)
{
    const JellyLook *lk = &JELLY_LOOK[look];
    uint16_t tent = glow ? JELLY_GLOW_RIM : lk->tent;
    int rx = JELLY_PULSE[frame][0], h = JELLY_PULSE[frame][1];

    if (detail >= 2) {                          /* tentacles, behind the bell */
        for (int t = 0; t < JELLY_TENTACLES; t++)
            for (int r = 1; r <= JELLY_TENT_LEN[t]; r++) {
                int ph = frame * JELLY_WAVE_PH_FRAME + r * JELLY_WAVE_PH_ROW +
                         t * JELLY_WAVE_PH_TENT;
                int dx = (sin_q8(ph) * JELLY_WAVE_AMP) >> 8;

                if (glow && (r & 1))
                    continue;               /* a dotted, glowing thread   */
                cv_pixel(c, cx + JELLY_TENT_U[t] * rx / JELLY_BELL_RX_FULL + dx, by + r,
                         tent);
            }
    }
    for (int r = 0; r < h; r++) {               /* the bell, base upward       */
        int w = dome_half(rx, h, r);
        uint16_t col = lk->col;

        if (glow)
            col = r == 0 || r >= h - 1 ? JELLY_GLOW_RIM : lk->hi;
        else if (detail >= 3 && r == 0)
            col = lk->hi;                       /* a glowing rim               */
        else if (detail >= 3 && r >= h - 2)
            col = lk->hi;                       /* a lighter top               */
        cv_hline(c, cx - w, by - r, 2 * w + 1, col);
    }
    if (detail >= 3 && !glow)                   /* a darker patch inside       */
        cv_hline(c, cx - rx / 2, by - h / 2, rx + 1, lk->lo);
}

/* Sprites: one per look and picture of the pulse, baked when first needed and
 * forgotten when the detail level changes */
typedef struct { int look, frame; } JellyBake;

static uint8_t     sprite_buf[SPRITE_JELLY_BYTES];
static SpriteStore sprites = { sprite_buf, SPRITE_JELLY_BYTES, 0 };
static uint16_t    sprite_off[JELLY_LOOKS][JELLY_FRAMES];

static void sprites_forget(void)
{
    sprite_store_clear(&sprites);
    memset(sprite_off, 0, sizeof sprite_off);
}

static void bake_jelly(Canvas *c, int cx, int cy, const void *arg)
{
    const JellyBake *b = arg;

    draw_jelly_at(c, cx, cy, b->frame, b->look, 0);
}

static void draw_jelly(Canvas *c, const Jelly *j, int slot, int shift)
{
    int look = slot % JELLY_LOOKS;
    int cx = j->kx + shift;

    if (settings_count(ROW_ART) == ART_SPRITES) {
        uint16_t *off = &sprite_off[look][j->kframe];

        if (*off == SPRITE_NOT_BAKED) {
            JellyBake b = { look, j->kframe };

            *off = sprite_bake(&sprites, JELLY_BOX_HX, JELLY_BOX_HX,
                               JELLY_BOX_UP, JELLY_BOX_DOWN, bake_jelly, &b);
        }
        if (*off != SPRITE_FAILED) {
            sprite_draw(c, &sprites, *off, cx, j->ky, 1, 256);
            return;
        }
    }
    draw_jelly_at(c, cx, j->ky, j->kframe, look, 0);
}

/* pass 0 is in the water, before the light is tinted; pass 1 comes after it,
 * for the jellies that glow at night (their light is their own) */
void jellies_compose(Canvas *c, int shift, int glow_pass)
{
    int night = light_is_night();

    for (int i = 0; i < JELLY_MAX; i++) {
        const Jelly *j = &jellies[i];
        int cx = j->kx + shift;
        int glows = night && JELLY_LOOK[i % JELLY_LOOKS].glows;

        if (!j->live)
            continue;
        if (!cv_overlaps(c, cx - JELLY_BOX_HX, j->ky - JELLY_BOX_UP,
                         cx + JELLY_BOX_HX, j->ky + JELLY_BOX_DOWN))
            continue;
        if (glows != glow_pass)
            continue;
        if (glows)
            draw_jelly_at(c, cx, j->ky, j->kframe, i % JELLY_LOOKS, 1);
        else
            draw_jelly(c, j, i, shift);
    }
}
