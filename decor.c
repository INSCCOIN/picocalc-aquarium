/*
 * decor.c - the decor (see decor.h). Portable C, integer only.
 *
 * A rock is a few rounded domes side by side, a piece of driftwood is a row of
 * one pixel columns that follows the sand under it, and a castle is a stack of
 * rectangles (two towers, a keep, battlements and a gate). The detail level
 * adds shading (2) and then brick lines, and wood grain (3).
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "decor.h"
#include "fixmath.h"
#include "render.h"
#include "settings.h"
#include "tank.h"

typedef struct {
    int16_t x, y;                   /* world position of the foot              */
    uint8_t live;
} Decor;

static Decor decor[DECOR_MAX];
static int   details[DECOR_KINDS] = { -1, -1, -1 };

/* the half width of every row of every dome, by size, dome and whether the
 * dome is one pixel taller (worked out once, since a square root by counting
 * is slow to do for every redraw) */
static uint8_t rock_w[3][3][2][ROCK_ROWS_MAX];
static int     rock_w_made;

static void make_rock_widths(void)
{
    for (int s = 0; s < 3; s++) {
        for (int k = 0; k < ROCK_DOME_COUNT[s]; k++) {
            for (int tall = 0; tall < 2; tall++) {
                int rx = ROCK_DOME[s][k][1];
                int h = ROCK_DOME[s][k][2] + tall;

                for (int r = 0; r < h; r++)
                    rock_w[s][k][tall][r] = (uint8_t)dome_half(rx, h, r);
            }
        }
    }
    rock_w_made = 1;
}

/* ===================================================================== */
/*  Size and place                                                        */
/* ===================================================================== */
/* the half width and the height of the box that holds a decor item */
static void box_of(int kind, int slot, int *hx, int *h)
{
    if (kind == DC_ROCK) {
        int size = DECOR_VARIANT[DECOR_FIRST[kind] + slot];

        *hx = ROCK_BOX_HX[size];
        *h = ROCK_BOX_H[size];
    } else if (kind == DC_WOOD) {
        *hx = WOOD_BOX_HX;
        *h = WOOD_BOX_H;
    } else {
        *hx = CASTLE_BOX_HX;
        *h = CASTLE_BOX_H;
    }
}

/* the lowest point of the sand across a width, which is where the foot goes */
static int foot_under(int x, int hx)
{
    int low = 0;

    for (int dx = -hx; dx <= hx; dx++) {
        int wx = clamp(x + dx, 0, WORLD_W - 1);
        int top = tank_sand_top(wx);

        if (top > low)
            low = top;
    }
    return low + DECOR_SINK;
}

static void mark_decor(const Decor *d, int kind, int slot, int view_x)
{
    int hx, h;

    box_of(kind, slot, &hx, &h);
    rd_dirty_rect(d->x - hx - view_x, d->y - h, 2 * hx + 1, h + 3);
}

/* ===================================================================== */
/*  Settings                                                              */
/* ===================================================================== */
void decor_apply_settings(int view_x)
{
    if (!rock_w_made)
        make_rock_widths();
    for (int kind = 0; kind < DECOR_KINDS; kind++) {
        int n = settings_count(DECOR_ROW[kind]);
        int det = settings_detail(DECOR_ROW[kind]);

        if (det != details[kind]) {
            for (int i = 0; i < DECOR_SLOTS[kind]; i++) {
                const Decor *d = &decor[DECOR_FIRST[kind] + i];
                if (d->live)
                    mark_decor(d, kind, i, view_x);
            }
            details[kind] = det;
        }
        for (int i = 0; i < DECOR_SLOTS[kind]; i++) {
            int slot = DECOR_FIRST[kind] + i;
            Decor *d = &decor[slot];

            if (i < n && !d->live) {
                int hx, h;

                box_of(kind, i, &hx, &h);
                d->x = DECOR_X[slot];
                d->y = (int16_t)foot_under(d->x, kind == DC_WOOD ? 0 : hx);
                d->live = 1;
                mark_decor(d, kind, i, view_x);
            } else if (i >= n && d->live) {
                mark_decor(d, kind, i, view_x);
                d->live = 0;
            }
        }
    }
}

/* ===================================================================== */
/*  Rocks                                                                 */
/* ===================================================================== */
static void draw_rock(Canvas *c, const Decor *d, int slot, int det, int view_x)
{
    int size = DECOR_VARIANT[DECOR_FIRST[DC_ROCK] + slot];
    const DecorPal *pal = &ROCK_PAL[slot & 1];
    int cx = d->x - view_x;

    for (int k = 0; k < ROCK_DOME_COUNT[size]; k++) {
        int dx = ROCK_DOME[size][k][0];
        int tall = (slot + k) & 1;
        int h = ROCK_DOME[size][k][2] + tall;

        for (int r = 0; r < h; r++) {
            int y = d->y - r;
            int w = rock_w[size][k][tall][r];
            int x0 = cx + dx - w;
            int len = 2 * w + 1;

            cv_hline(c, x0, y, len, pal->col);
            if (det >= 2) {
                if (r < 2)
                    cv_hline(c, x0, y, len, pal->lo);           /* shaded foot  */
                else if (r >= h - 2)
                    cv_hline(c, x0 + len / 4, y, len / 2, pal->hi); /* lit top  */
            }
            if (det >= 3 && r >= 2) {
                cv_pixel(c, x0, y, pal->hi);                    /* lit side     */
                cv_pixel(c, x0 + len - 1, y, pal->lo);          /* shaded side  */
                if ((r * 5 + slot * 3 + k * 7) % 6 == 0)        /* a speckle    */
                    cv_pixel(c, x0 + 2 + (r * 3 + slot) % (len > 5 ? len - 4 : 1),
                             y, pal->lo);
            }
        }
    }
}

/* ===================================================================== */
/*  Driftwood                                                             */
/* ===================================================================== */
static void draw_wood(Canvas *c, const Decor *d, int slot, int det, int view_x)
{
    int flip = DECOR_VARIANT[DECOR_FIRST[DC_WOOD] + slot];
    int cx = d->x - view_x;
    int sgn = flip ? -1 : 1;

    for (int dx = -WOOD_HALF; dx <= WOOD_HALF; dx++) {
        int x = cx + dx;

        if (x < c->x || x >= c->x + c->w)
            continue;
        int u = (sgn * dx + WOOD_HALF) * 256 / (2 * WOOD_HALF);    /* 0 root, 256 tip */
        int t = WOOD_T_ROOT - (WOOD_T_ROOT - WOOD_T_TIP) * u / 256;
        int lift = WOOD_ARCH * (WOOD_HALF * WOOD_HALF - dx * dx) /
                   (WOOD_HALF * WOOD_HALF);
        int bottom = tank_sand_top(clamp(d->x + dx, 0, WORLD_W - 1)) + 1 - lift;
        int top = bottom - t;

        cv_rect(c, x, top, 1, t, WOOD_PAL.col);
        if (det >= 2) {
            cv_pixel(c, x, top, WOOD_PAL.hi);
            cv_pixel(c, x, bottom - 1, WOOD_PAL.lo);
        }
        if (det >= 3) {
            if ((dx + slot * 5 + 100) % 11 < 6)             /* grain lines  */
                cv_pixel(c, x, top + t / 3, WOOD_PAL.lo);
            if ((dx + slot * 3 + 100) % 13 < 5 && t >= 10)
                cv_pixel(c, x, top + 2 * t / 3, WOOD_PAL.lo);
            if (iabs(dx + sgn * 14) <= 1 && t >= 8)         /* a knot       */
                cv_rect(c, x - 1, top + t / 2 - 1, 3, 3, WOOD_PAL.lo);
        }
    }

    /* the stub: a short branch rising from the top of the trunk */
    int sx = d->x - sgn * WOOD_STUB_AT;
    int lift = WOOD_ARCH * (WOOD_HALF * WOOD_HALF - WOOD_STUB_AT * WOOD_STUB_AT) /
               (WOOD_HALF * WOOD_HALF);
    int u = (sgn * (-sgn * WOOD_STUB_AT) + WOOD_HALF) * 256 / (2 * WOOD_HALF);
    int t = WOOD_T_ROOT - (WOOD_T_ROOT - WOOD_T_TIP) * u / 256;
    int sy = tank_sand_top(clamp(sx, 0, WORLD_W - 1)) + 1 - lift - t;

    for (int i = 0; i < WOOD_STUB_LEN; i++) {
        int w = 5 - i / 8;

        cv_rect(c, sx - view_x - sgn * (i * 2 / 3) - w / 2, sy - i, w, 1,
                WOOD_PAL.col);
        if (det >= 2)
            cv_pixel(c, sx - view_x - sgn * (i * 2 / 3) - w / 2, sy - i,
                     WOOD_PAL.hi);
    }
}

/* ===================================================================== */
/*  Castle                                                                */
/* ===================================================================== */
/* a block of stone, lit on its left edge and top, shaded on its right edge */
static void stone_block(Canvas *c, int x0, int y0, int w, int h, int det)
{
    cv_rect(c, x0, y0, w, h, CASTLE_PAL.col);
    if (det >= 2) {
        cv_hline(c, x0, y0, w, CASTLE_PAL.hi);
        cv_rect(c, x0, y0, 1, h, CASTLE_PAL.hi);
        cv_rect(c, x0 + w - 1, y0, 1, h, CASTLE_PAL.lo);
    }
}

/* the battlements along the top of a block */
static void merlons(Canvas *c, int x0, int w, int ytop, int step, int det)
{
    for (int x = 0; x + CASTLE_MERLON_W <= w; x += step)
        stone_block(c, x0 + x, ytop - CASTLE_MERLON_H, CASTLE_MERLON_W,
                    CASTLE_MERLON_H, det);
}

/* rows of bricks: a mortar line every CASTLE_BRICK_H, joints between */
static void bricks(Canvas *c, int x0, int y0, int w, int h)
{
    for (int y = y0 + CASTLE_BRICK_H; y < y0 + h; y += CASTLE_BRICK_H)
        cv_hline(c, x0, y, w, CASTLE_MORTAR);
    for (int y = y0; y < y0 + h; y += CASTLE_BRICK_H) {
        int off = (((y - y0) / CASTLE_BRICK_H) & 1) ? 6 : 0;

        for (int x = x0 + 6 + off; x < x0 + w - 1; x += 12)
            cv_rect(c, x, y + 1, 1, CASTLE_BRICK_H - 1, CASTLE_MORTAR);
    }
}

static void draw_castle(Canvas *c, const Decor *d, int det, int view_x)
{
    int cx = d->x - view_x;
    int b = d->y;                                   /* the foot             */
    int tw = CASTLE_TOWER_X1 - CASTLE_TOWER_X0 + 1; /* width of a tower     */
    int kw = 2 * CASTLE_KEEP_X + 1;                 /* width of the keep    */

    /* the keep behind, then the towers */
    stone_block(c, cx - CASTLE_KEEP_X, b - CASTLE_KEEP_H, kw, CASTLE_KEEP_H, det);
    merlons(c, cx - CASTLE_KEEP_X, kw, b - CASTLE_KEEP_H,
            (kw - CASTLE_MERLON_W) / 4, det);
    for (int side = -1; side <= 1; side += 2) {
        int x0 = side < 0 ? cx - CASTLE_TOWER_X1 : cx + CASTLE_TOWER_X0;

        stone_block(c, x0, b - CASTLE_TOWER_H, tw, CASTLE_TOWER_H, det);
        merlons(c, x0, tw, b - CASTLE_TOWER_H, (tw - CASTLE_MERLON_W) / 2, det);
    }

    if (det >= 3) {
        bricks(c, cx - CASTLE_KEEP_X, b - CASTLE_KEEP_H, kw, CASTLE_KEEP_H);
        bricks(c, cx - CASTLE_TOWER_X1, b - CASTLE_TOWER_H, tw, CASTLE_TOWER_H);
        bricks(c, cx + CASTLE_TOWER_X0, b - CASTLE_TOWER_H, tw, CASTLE_TOWER_H);
    }

    /* the gate: a straight part with a round arch above it */
    cv_rect(c, cx - CASTLE_GATE_HW, b - CASTLE_GATE_H, 2 * CASTLE_GATE_HW + 1,
            CASTLE_GATE_H, CASTLE_DARK);
    for (int r = 0; r < CASTLE_GATE_HW; r++) {
        int w = dome_half(CASTLE_GATE_HW, CASTLE_GATE_HW, r);

        cv_hline(c, cx - w, b - CASTLE_GATE_H - 1 - r, 2 * w + 1, CASTLE_DARK);
    }
    if (det >= 3) {                                 /* a portcullis          */
        for (int x = -CASTLE_GATE_HW + 3; x < CASTLE_GATE_HW; x += 5)
            cv_rect(c, cx + x, b - CASTLE_GATE_H - 6, 1, CASTLE_GATE_H + 6,
                    CASTLE_PAL.lo);
        for (int y = 4; y < CASTLE_GATE_H + 6; y += 8)
            cv_hline(c, cx - CASTLE_GATE_HW + 1, b - y, 2 * CASTLE_GATE_HW - 1,
                     CASTLE_PAL.lo);
    }

    if (det >= 2) {                                 /* windows               */
        int tcx = (CASTLE_TOWER_X0 + CASTLE_TOWER_X1) / 2;

        for (int side = -1; side <= 1; side += 2) {
            cv_rect(c, cx + side * tcx - 1, b - 80, 3, 10, CASTLE_DARK);
            cv_rect(c, cx + side * tcx - 1, b - 48, 3, 10, CASTLE_DARK);
            cv_rect(c, cx + side * 19 - 2, b - 56, 5, 10, CASTLE_DARK);
        }
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
void decor_compose(Canvas *c, int view_x)
{
    for (int kind = 0; kind < DECOR_KINDS; kind++) {
        int det = details[kind];

        for (int i = 0; i < DECOR_SLOTS[kind]; i++) {
            const Decor *d = &decor[DECOR_FIRST[kind] + i];
            int hx, h;

            if (!d->live)
                continue;
            box_of(kind, i, &hx, &h);
            if (!cv_overlaps(c, d->x - view_x - hx, d->y - h,
                             d->x - view_x + hx, d->y + 2))
                continue;
            if (kind == DC_ROCK)
                draw_rock(c, d, i, det, view_x);
            else if (kind == DC_WOOD)
                draw_wood(c, d, i, det, view_x);
            else
                draw_castle(c, d, det, view_x);
        }
    }
}
