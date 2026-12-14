/*
 * visitors.c - mantas, whales, the giant squid, siphonophores, black
 * smokers and the whale fall (see visitors.h). Portable C, integer only.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "decor.h"
#include "fixmath.h"
#include "light.h"
#include "render.h"
#include "seasons.h"
#include "settings.h"
#include "tank.h"
#include "visitors.h"
#include "world.h"

enum { BIG_NONE, BIG_MANTA, BIG_WHALE };

typedef struct {
    int32_t x, y;           /* centre, 1/256 pixel                        */
    int32_t gone;           /* how far it has come, 1/256 pixel           */
    int16_t kx, ky;         /* where it was last drawn                    */
    int8_t  f;              /* +1 right, -1 left                          */
    uint8_t kind, ph;
} Big;

typedef struct {
    int16_t x, y;           /* where it hangs                             */
    uint8_t ph;
} Siphon;

#define DEEP_L  (TRENCH_X0 + TRENCH_SLOPE - 10)
#define DEEP_R  (TRENCH_X0 + TRENCH_W - TRENCH_SLOPE + 10)

static Big      big, squid;
static Siphon   siphons[SIPHON_MAX];
static int      on = 1, siphon_n;
static int32_t  big_wait, squid_wait;   /* ticks until the next one       */
static int      squid_turns, next_call;
static uint32_t rng_state = 23;

/* each kind's reach from its centre, for marking it */
static const int16_t BIG_HW[3] = { 0, 50, 72 }, BIG_HH[3] = { 0, 30, 30 };
#define SQUID_HW 66
#define SQUID_HH 20

static const char *const CALL_NAMES[3] = { "A MANTA RAY", "A WHALE", "A GIANT SQUID" };

void visitors_reseed(uint32_t seed)
{
    rng_state = seed * 2246822519u + 23u;
    big_wait = (int32_t)rng_range(&rng_state, VISIT_GAP_MIN / 2, VISIT_GAP_MAX / 2) * TICKS_PER_SEC;
    squid_wait = (int32_t)rng_range(&rng_state, SQUID_GAP_MIN / 2, SQUID_GAP_MAX / 2) * TICKS_PER_SEC;
}

static void mark_siphon(const Siphon *s)
{
    rd_dirty_world(s->x - 16, s->y - 6, 32, SIPHON_BEADS * 4 + 14);
}

static void mark_deep_things(void)
{
    int n = decor_vent_count();

    for (int i = 0; i < n; i++) {
        int x, y;

        decor_vent(i, &x, &y);
        if (y > DARK_ZONE_Y)
            rd_dirty_world(x - 22, y - 80, 44, 100);
    }
    rd_dirty_world(WHALEFALL_X - 30, TRENCH_FLOOR_Y - 40, 60, 50);
}

void visitors_apply_settings(void)
{
    int want_on = settings_count(ROW_VISITORS) != 0;
    int n = want_on ? clamp(settings_count(ROW_SIPHON), 0, SIPHON_MAX) : 0;

    for (int i = 0; i < SIPHON_MAX; i++) {
        Siphon *s = &siphons[i];

        if (i < n && i >= siphon_n) {
            s->x = (int16_t)rng_range(&rng_state, DEEP_L + 16, DEEP_R - 16);
            s->y = (int16_t)rng_range(&rng_state, DARK_ZONE_Y + 30, TRENCH_FLOOR_Y - 90);
            s->ph = (uint8_t)rng_next(&rng_state);
            mark_siphon(s);
        } else if (i >= n && i < siphon_n) {
            mark_siphon(s);
        }
    }
    siphon_n = n;
    if (want_on != on) {
        on = want_on;
        mark_deep_things();
        if (!on) {
            if (big.kind)
                rd_dirty_world(big.kx - BIG_HW[big.kind], big.ky - BIG_HH[big.kind],
                               2 * BIG_HW[big.kind], 2 * BIG_HH[big.kind]);
            if (squid.kind)
                rd_dirty_world(squid.kx - SQUID_HW, squid.ky - SQUID_HH,
                               2 * SQUID_HW, 2 * SQUID_HH);
            big.kind = squid.kind = 0;
        }
    }
}

static int in_view(int x, int y, int hw, int hh, int view_x, int view_y)
{
    return iabs(wrap_dx(view_x + rd_view_w() / 2, x)) < rd_view_w() / 2 + hw &&
           y + hh > view_y && y - hh < view_y + rd_view_h();
}

/* a manta or a whale, just off one side of the view and heading in */
static void start_big(int kind, int view_x, int view_y)
{
    int hw = BIG_HW[kind];
    int y0 = kind == BIG_MANTA ? 90 : 120, y1 = kind == BIG_MANTA ? 480 : 470;
    int hh = BIG_HH[kind] + 16;
    int a = clamp(view_y + hh + 30, y0, y1), b = clamp(view_y + rd_view_h() - hh, y0, y1);

    big.kind = (uint8_t)kind;
    big.f = (rng_next(&rng_state) & 1) ? 1 : -1;
    big.x = (int32_t)wrap_x(view_x + rd_view_w() / 2 - big.f * (rd_view_w() / 2 + hw + 4)) * 256;
    big.y = (int32_t)(a < b ? rng_range(&rng_state, a, b) : rng_range(&rng_state, y0, y1)) * 256;
    big.gone = 0;
    big.ph = (uint8_t)rng_next(&rng_state);
    big.kx = (int16_t)(big.x >> 8);
    big.ky = (int16_t)(big.y >> 8);
}

static void start_squid(void)
{
    squid.kind = 1;
    squid.f = (rng_next(&rng_state) & 1) ? 1 : -1;
    squid.x = (int32_t)(squid.f > 0 ? DEEP_L : DEEP_R) * 256;
    squid.y = (int32_t)rng_range(&rng_state, TRENCH_FLOOR_Y - 110, TRENCH_FLOOR_Y - 40) * 256;
    squid.ph = (uint8_t)rng_next(&rng_state);
    squid.kx = (int16_t)(squid.x >> 8);
    squid.ky = (int16_t)(squid.y >> 8);
    squid_turns = 0;
}

/* which visitor the season brings, or none this time */
static int season_pick(void)
{
    int r = (int)(rng_next(&rng_state) % 100u);

    switch (seasons_now()) {
    case SEA_SUMMER: return BIG_MANTA;
    case SEA_WINTER: return BIG_WHALE;
    case SEA_SPRING: return r < 60 ? BIG_MANTA : BIG_NONE;
    case SEA_AUTUMN: return r < 60 ? BIG_WHALE : BIG_NONE;
    default:         return r < 50 ? BIG_MANTA : BIG_WHALE;
    }
}

const char *visitors_call(void)
{
    int vx, vy, k;

    if (!on)
        return 0;
    tank_view(&vx, &vy);
    k = next_call;
    next_call = (next_call + 1) % 3;
    if (k < 2) {
        if (big.kind)
            rd_dirty_world(big.kx - BIG_HW[big.kind], big.ky - BIG_HH[big.kind],
                           2 * BIG_HW[big.kind], 2 * BIG_HH[big.kind]);
        start_big(k == 0 ? BIG_MANTA : BIG_WHALE, vx, vy);
    } else {
        if (squid.kind)
            rd_dirty_world(squid.kx - SQUID_HW, squid.ky - SQUID_HH,
                           2 * SQUID_HW, 2 * SQUID_HH);
        start_squid();
    }
    return CALL_NAMES[k];
}

static void move_mark(int16_t *kx, int16_t *ky, int32_t x, int32_t y, int hw, int hh,
                      int force)
{
    int xi = (int)(x >> 8), yi = (int)(y >> 8);

    if (xi != *kx || yi != *ky || force) {
        rd_dirty_world(*kx - hw, *ky - hh, 2 * hw, 2 * hh);
        *kx = (int16_t)xi;
        *ky = (int16_t)yi;
        rd_dirty_world(*kx - hw, *ky - hh, 2 * hw, 2 * hh);
    }
}

void visitors_update(uint32_t tick, int view_x, int view_y)
{
    if (!on)
        return;

    /* the big visitor near the surface */
    if (!big.kind) {
        if (--big_wait <= 0) {
            int k = season_pick();

            big_wait = (int32_t)rng_range(&rng_state, VISIT_GAP_MIN, VISIT_GAP_MAX) * TICKS_PER_SEC;
            if (k != BIG_NONE)
                start_big(k, view_x, view_y);
        }
    } else {
        int speed = big.kind == BIG_MANTA ? 230 : 110;
        int hw = BIG_HW[big.kind], hh = BIG_HH[big.kind];

        big.x = wrap_x256(big.x + big.f * speed);
        big.gone += speed;
        if (big.kind == BIG_MANTA)          /* it rises and dips a little */
            big.y += sin_q8((int)(tick + big.ph * 4)) / 8;
        move_mark(&big.kx, &big.ky, big.x, big.y, hw, hh, (tick & 1) == 0);
        if ((big.gone > (int32_t)WORLD_W * 128 &&
             !in_view(big.kx, big.ky, hw, hh, view_x, view_y)) ||
            big.gone > (int32_t)WORLD_W * 512) {
            rd_dirty_world(big.kx - hw, big.ky - hh, 2 * hw, 2 * hh);
            big.kind = BIG_NONE;
        }
    }

    /* the giant squid in the trench */
    if (!squid.kind) {
        if (--squid_wait <= 0) {
            squid_wait = (int32_t)rng_range(&rng_state, SQUID_GAP_MIN, SQUID_GAP_MAX) * TICKS_PER_SEC;
            start_squid();
        }
    } else {
        int xi = (int)(squid.x >> 8);

        /* it jets in pulses: quicker, then coasting */
        int pulse = sin_q8((int)(tick * 3 + squid.ph));

        squid.x += squid.f * (70 + (pulse > 0 ? pulse / 2 : 0));
        squid.y += sin_q8((int)(tick + squid.ph * 3)) / 16;
        if ((squid.f > 0 && xi > DEEP_R - 30) || (squid.f < 0 && xi < DEEP_L + 30)) {
            squid.f = (int8_t)-squid.f;
            squid_turns++;
        }
        move_mark(&squid.kx, &squid.ky, squid.x, squid.y, SQUID_HW, SQUID_HH,
                  (tick & 1) == 0);
        if (squid_turns >= 3 &&
            !in_view(squid.kx, squid.ky, SQUID_HW, SQUID_HH, view_x, view_y)) {
            rd_dirty_world(squid.kx - SQUID_HW, squid.ky - SQUID_HH,
                           2 * SQUID_HW, 2 * SQUID_HH);
            squid.kind = 0;
        }
    }

    /* the slow things: siphonophores sway, smoke rises */
    if ((tick & 3) == 0) {
        for (int i = 0; i < siphon_n; i++)
            if (in_view(siphons[i].x, siphons[i].y + 20, 20, 40, view_x, view_y))
                mark_siphon(&siphons[i]);
        if (view_y + rd_view_h() > DARK_ZONE_Y) {
            int n = decor_vent_count();

            for (int i = 0; i < n; i++) {
                int x, y;

                decor_vent(i, &x, &y);
                if (y > DARK_ZONE_Y && in_view(x, y - 30, 20, 50, view_x, view_y))
                    rd_dirty_world(x - 14, y - 74, 28, 76);
            }
        }
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */

/* darken a pixel to about 70%: the shadow of something far off */
static void shade(Canvas *c, int x, int y)
{
    if (x < c->x || y < c->y || x >= c->x + c->w || y >= c->y + c->h)
        return;
    uint16_t *p = &c->px[(y - c->y) * c->w + (x - c->x)];

    *p = (uint16_t)(((*p >> 1) & 0x7BEF) + ((*p >> 2) & 0x39E7));
}

static void shade_v(Canvas *c, int x, int y0, int y1)
{
    if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
    }
    for (int y = y0; y <= y1; y++)
        shade(c, x, y);
}

static void vline2(Canvas *c, int x, int y0, int y1, uint16_t col)
{
    if (y0 > y1) {
        int t = y0;
        y0 = y1;
        y1 = t;
    }
    cv_vline(c, x, y0, y1 - y0 + 1, col);
}

static void draw_whale(Canvas *c, const Big *b, int shift)
{
    int cx = b->kx + shift, cy = b->ky, f = b->f;
    int beat = sin_q8((int)(tank_ticks() * 2 + b->ph)) * 5 / 256;

    if (!cv_overlaps(c, cx - 72, cy - 24, cx + 72, cy + 24))
        return;
    for (int u = -66; u <= 64; u++) {
        int x = cx + f * u, top, bot, off = 0;

        if (u < -34)
            off = beat * (-34 - u) / 32;
        if (u >= -40) {
            int h = u > 46 ? 14 - (u - 46) * 2 / 3
                  : u > -8 ? 14
                  : 3 + 11 * (u + 40) / 32;

            top = -h + (u > 30 ? (u - 30) / 6 : 0);
            bot = h * 4 / 5 + 2;
            shade_v(c, x, cy + top + off, cy + bot + off);
        } else if (u >= -52) {
            shade_v(c, x, cy - 2 + off, cy + 2 + off);  /* the tail stock */
        } else {                                        /* the flukes      */
            int half = 3 + (-52 - u) * 3 / 4;

            shade_v(c, x, cy - half + off - 2, cy + half / 3 + off);
        }
    }
    for (int k = 0; k < 16; k++) {                      /* a long flipper  */
        int u = 26 - k, v = 12 + k * 3 / 4;

        shade_v(c, cx + f * u, cy + v, cy + v + 2);
    }
}

static void draw_manta(Canvas *c, const Big *b, int shift)
{
    int cx = b->kx + shift, cy = b->ky, f = b->f;
    int w = sin_q8((int)(tank_ticks() * 3 + b->ph));
    int tip = -w * 22 / 256;                            /* the wing tip    */
    uint16_t top = PIX(40, 46, 66), under = PIX(215, 220, 232);

    if (!cv_overlaps(c, cx - 50, cy - 26, cx + 50, cy + 26))
        return;
    for (int px = -46; px <= 22; px++) {                /* the tail        */
        int u = px;

        if (u < -18)
            cv_pixel(c, cx + f * u, cy + (u < -36 ? 1 : 0), top);
    }
    for (int u = -18; u <= 22; u++) {                   /* the body        */
        int h = u > 12 ? (22 - u) / 2 + 1 : u < -12 ? (u + 20) / 2 : 4;

        if (h < 1)
            h = 1;
        vline2(c, cx + f * u, cy - h, cy, top);
        vline2(c, cx + f * u, cy + 1, cy + h / 2 + 1, under);
    }
    /* the wings, both seen: the far one above the body, the near one
     * below it, beating up and down together */
    for (int u = -12; u <= 16; u++) {
        int k = u <= -4 ? (u + 12) * 256 / 8 : (16 - u) * 256 / 20;
        int far = -(16 + tip / 3) * k / 256, near = (13 - tip / 3) * k / 256;
        int x = cx + f * u;

        if (far < -1) {
            vline2(c, x, cy + far, cy - 1, top);
            cv_pixel(c, x, cy + far, PIX(70, 78, 100));
        }
        if (near > 1) {
            vline2(c, x, cy + 1, cy + near, tip > 6 ? under : top);
            cv_pixel(c, x, cy + near, PIX(25, 28, 40));
        }
    }
    for (int u = -6; u <= 12; u++)                      /* white shoulders */
        cv_pixel(c, cx + f * u, cy + 2, under);
    cv_pixel(c, cx + f * 23, cy - 2, top);              /* the head fins   */
    cv_pixel(c, cx + f * 24, cy - 3, top);
    cv_pixel(c, cx + f * 23, cy + 2, top);
    cv_pixel(c, cx + f * 24, cy + 3, top);
    cv_pixel(c, cx + f * 18, cy - 2, PIX(10, 10, 15)); /* the eye         */
}

static void draw_squid(Canvas *c, const Big *s, int shift, int glow)
{
    int cx = s->kx + shift, cy = s->ky, f = s->f;
    uint32_t t = tank_ticks();
    uint16_t body = PIX(185, 70, 55), back = PIX(140, 45, 40);

    if (!cv_overlaps(c, cx - SQUID_HW, cy - SQUID_HH, cx + SQUID_HW, cy + SQUID_HH))
        return;
    if (glow) {                                         /* the great eye   */
        cv_pixel(c, cx - f * 3, cy - 3, PIX(150, 200, 255));
        cv_pixel(c, cx - f * 3 - 1, cy - 3, PIX(220, 240, 255));
        return;
    }
    for (int u = 0; u <= 32; u++) {                     /* the mantle      */
        int h = u < 18 ? 7 : 7 * (32 - u) / 14;
        int x = cx + f * u;

        vline2(c, x, cy - h, cy + h, body);
        if (h > 1)
            vline2(c, x, cy - h, cy - h + 1, back);
        if (u > 3 && u < 26 && ((u + (int)s->ph) % 5) == 0)
            cv_pixel(c, x, cy - 2 + (u & 3), back);     /* blotches        */
        if (u >= 21) {                                  /* the fins        */
            int fh = h + (u - 20) * 2 / 3 + 1;

            vline2(c, x, cy - fh, cy - h, back);
            vline2(c, x, cy + h, cy + fh, back);
        }
    }
    for (int u = -6; u < 0; u++)                        /* the head        */
        vline2(c, cx + f * u, cy - 4, cy + 4, body);
    for (int k = 0; k < 8; k++) {                       /* eight arms      */
        int v0 = -4 + k + (k >= 4);

        for (int u = -7; u >= -34 + (k & 1) * 4; u--) {
            int wv = sin_q8((int)(t * 4) + u * 14 + k * 32) * (-u) / (256 * 7);
            cv_pixel(c, cx + f * u, cy + v0 * (u + 44) / 37 + wv, k & 1 ? body : back);
        }
    }
    for (int k = 0; k < 2; k++) {                       /* two long ones   */
        int v0 = k ? 2 : -2, wv = 0;

        for (int u = -7; u >= -58; u--) {
            wv = sin_q8((int)(t * 3) + u * 8 + k * 90) * (-u) / (256 * 9);
            cv_pixel(c, cx + f * u, cy + v0 + wv, back);
        }
        cv_rect(c, cx + f * -59 - (f < 0 ? 0 : 3), cy + v0 + wv - 1, 4, 3, body);
    }
    cv_rect(c, cx - f * 3 - 1, cy - 3, 4, 4, PIX(235, 235, 225));
    cv_rect(c, cx - f * 3, cy - 2, 2, 2, PIX(10, 10, 10));
}

static void draw_siphon(Canvas *c, const Siphon *s, int shift)
{
    uint32_t t = tank_ticks();
    int x0 = s->x + shift + (sin_q8((int)(t / 4) + s->ph) * 8) / 256;
    int y0 = s->y + (sin_q8((int)(t / 6) + s->ph * 3) * 5) / 256;

    if (!cv_overlaps(c, x0 - 14, y0 - 4, x0 + 14, y0 + SIPHON_BEADS * 4 + 6))
        return;
    cv_rect(c, x0 - 1, y0 - 2, 3, 3, PIX(200, 240, 255));  /* the float  */
    for (int j = 1; j <= SIPHON_BEADS; j++) {
        int x = x0 + (sin_q8((int)(t * 2) + j * 24 + s->ph) * 3 * j) / (256 * SIPHON_BEADS / 2);
        int y = y0 + j * 4;
        int lit = ((int)(t / 3) - j * 2 + s->ph) & 15;
        uint16_t col = lit < 3 ? PIX(230, 250, 255)
                     : (j & 1) ? PIX(110, 200, 255) : PIX(190, 120, 255);

        cv_pixel(c, x, y, col);
        if (j < SIPHON_BEADS - 2) {
            cv_pixel(c, x - 1, y + 1, PIX(70, 130, 200));
            cv_pixel(c, x + 1, y + 1, PIX(70, 130, 200));
        }
    }
}

/* a black smoker: tube worms round its foot, and dark smoke rising */
static void draw_smoker(Canvas *c, int x, int y, int shift, int glow)
{
    static const int8_t WORM_DX[7] = { -15, -12, -9, -6, 9, 12, 16 };
    static const uint8_t WORM_H[7] = { 7, 11, 9, 5, 8, 12, 6 };
    uint32_t t = tank_ticks() / 4;

    x += shift;
    if (!cv_overlaps(c, x - 22, y - 80, x + 22, y + 20))
        return;
    if (glow) {                                         /* hot at the top  */
        cv_pixel(c, x, y - 1, (t & 1) ? PIX(255, 150, 60) : PIX(255, 210, 120));
        cv_pixel(c, x - 1, y, PIX(220, 90, 40));
        cv_pixel(c, x + 1, y, PIX(220, 90, 40));
        return;
    }
    for (int k = 0; k < 7; k++) {
        int wx = x + WORM_DX[k], foot = tank_sand_top(wx - shift);
        int top = foot - WORM_H[k];
        int sway = sin_q8((int)(tank_ticks() * 2) + k * 50) / 200;

        cv_vline(c, wx, top, WORM_H[k], PIX(235, 232, 220));
        cv_rect(c, wx - 1 + sway, top - 2, 3, 2, PIX(230, 30, 40));
    }
    for (int k = 0; k < 9; k++) {                       /* the smoke       */
        int age = (int)((t + (uint32_t)k * 9) % 72u);
        int sx = x + (sin_q8(age * 5 + k * 29) * age) / (256 * 6);
        int sy = y - 2 - age;
        int r = 1 + age / 20;
        uint16_t col = age < 30 ? PIX(28, 26, 30) : PIX(48, 48, 56);

        cv_rect(c, sx - r, sy - r + 1, 2 * r + 1, 2 * r - 1, col);
        cv_rect(c, sx - r + 1, sy - r, 2 * r - 1, 2 * r + 1, col);
    }
}

/* the bones of a whale on the trench floor */
static void draw_whale_fall(Canvas *c, int shift)
{
    int x0 = WHALEFALL_X + shift;
    uint16_t bone = PIX(132, 136, 150), dim = PIX(92, 98, 114);  /* after the tint */

    if (!cv_overlaps(c, x0 - 30, TRENCH_FLOOR_Y - 40, x0 + 30, TRENCH_FLOOR_Y + 10))
        return;
    for (int u = -24; u <= 22; u++) {
        int fy = tank_sand_top(WHALEFALL_X + u);

        if (u < 14) {
            cv_pixel(c, x0 + u, fy - 2, bone);              /* the spine   */
            if ((u & 1) == 0)
                cv_pixel(c, x0 + u, fy - 3, dim);
        }
        if (u > -14 && u < 10 && (u & 3) == 0) {            /* the ribs    */
            int h = 9 - iabs(u + 2) / 3;

            for (int k = 0; k < h; k++)
                cv_pixel(c, x0 + u + (k > h / 2 ? 1 : 0), fy - 3 - k, bone);
        }
        if (u >= 14) {                                      /* the skull   */
            int h = u < 19 ? 4 : 22 - u + 1;

            cv_vline(c, x0 + u, fy - 1 - h, h, bone);
        }
    }
    cv_pixel(c, x0 + 17, tank_sand_top(WHALEFALL_X + 17) - 4, PIX(20, 22, 30));
}

void visitors_compose(Canvas *c, int shift, int pass)
{
    if (!on)
        return;
    if (pass == VIS_DISTANT) {
        if (big.kind == BIG_WHALE)
            draw_whale(c, &big, shift);
        return;
    }
    if (c->y + c->h > DARK_ZONE_Y - 100) {
        int n = decor_vent_count();

        for (int i = 0; i < n; i++) {
            int x, y;

            decor_vent(i, &x, &y);
            if (y > DARK_ZONE_Y)
                draw_smoker(c, x, y, shift, pass == VIS_GLOW);
        }
    }
    if (pass == VIS_GLOW) {
        if (c->y + c->h > TRENCH_FLOOR_Y - 40)
            draw_whale_fall(c, shift);
        for (int i = 0; i < siphon_n; i++)
            draw_siphon(c, &siphons[i], shift);
        if (squid.kind)
            draw_squid(c, &squid, shift, 1);
        return;
    }
    if (squid.kind)
        draw_squid(c, &squid, shift, 0);
    if (big.kind == BIG_MANTA)
        draw_manta(c, &big, shift);
}
