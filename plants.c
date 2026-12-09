/*
 * plants.c - the plants (see plants.h). Portable C, integer only.
 *
 * A frond is a chain of segments standing on the sand. How far each segment
 * leans sideways is the water current at the segment's own height (the tank
 * gives it, so strength and eddies are the tank's), added up along the chain,
 * so the tip moves most and a change in the current ripples up the frond. A
 * pose is nothing but those sideways offsets, one per segment, in whole pixels;
 * it is worked out again every few ticks (how often is the detail level) and
 * only the segments that moved are marked for redrawing.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "plants.h"
#include "render.h"
#include "settings.h"
#include "tank.h"

typedef struct {
    int16_t x, y;                   /* world position of the roots          */
    int8_t  pose[PLANT_POSE_MAX];   /* sideways offset of each segment's top,
                                     * frond after frond                    */
    uint8_t live;
    uint8_t pct;                    /* its height, percent of the kind's    */
} Plant;

static Plant plants[PLANTS_MAX];
static int   details[PLANT_KINDS] = { -1, -1, -1, -1 };

/* the fixed size of the pose must hold the longest plant */
typedef char pose_fits[(5 * 7 <= PLANT_POSE_MAX && 5 * 9 <= PLANT_POSE_MAX &&
                        1 * 14 <= PLANT_POSE_MAX) ? 1 : -1];

/* ===================================================================== */
/*  Geometry of a frond                                                   */
/* ===================================================================== */
static int frond_variant(int slot, int f)
{
    return (f + slot * 3) & 7;
}

static int seg_len_of(const Plant *p, const PlantKind *k, int variant)
{
    int len = k->seg_len * FROND_PCT[variant] * p->pct / 10000;

    return len < 1 ? 1 : len;
}

static int root_x_of(const Plant *p, const PlantKind *k, int variant)
{
    return p->x + FROND_ROOT_DX[variant] * k->spread / 6;
}

/* ===================================================================== */
/*  Redraw marking                                                        */
/* ===================================================================== */
/* the plant's redraw box height: the kind's, scaled by this plant's height */
static int box_hy_of(const Plant *p, const PlantKind *k)
{
    return k->fronds ? k->box_hy * p->pct / 100 + 2 : k->box_hy;
}

static void mark_plant(const Plant *p, int kind, int view_x)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];

    int hy = box_hy_of(p, k);

    rd_dirty_rect(p->x - k->box_hx - view_x, p->y - hy,
                  2 * k->box_hx + 1, hy + PLANT_ROOT_SINK + 2);
}

static int min4(int a, int b, int c, int d)
{
    int m = a < b ? a : b;

    m = m < c ? m : c;
    return m < d ? m : d;
}

static int max4(int a, int b, int c, int d)
{
    int m = a > b ? a : b;

    m = m > c ? m : c;
    return m > d ? m : d;
}

/* ===================================================================== */
/*  Posing                                                                */
/* ===================================================================== */
/* the offsets of every segment top of every frond, from the current now */
static void compute_pose(const Plant *p, int kind, int slot, int8_t *out)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int level = clamp(settings_count(ROW_CURRENT), 0, CURRENT_LEVELS - 1);
    int pct = PLANT_CURRENT_PCT[level];

    for (int f = 0; f < k->fronds; f++) {
        int v = frond_variant(slot, f);
        int len = seg_len_of(p, k, v);
        int rx = root_x_of(p, k, v);
        int lean = FROND_LEAN[v] * k->lean / 8;
        int32_t acc = 0;                    /* the push so far, 1/256 pixel */

        for (int i = 0; i < k->segs; i++) {
            int ymid = p->y - i * len - len / 2;
            int off;

            acc += (int32_t)tank_current_at(rx, ymid) * k->gain / 256 * pct / 100;
            off = (int)(acc >> 8) + lean * (i + 1) * (i + 1) / (k->segs * k->segs);
            out[f * k->segs + i] = (int8_t)clamp(off, -PLANT_BEND_MAX, PLANT_BEND_MAX);
        }
    }
}

/* mark the segments whose position differs between two poses */
static void mark_changes(const Plant *p, int kind, int slot, const int8_t *a,
                         const int8_t *b, int view_x)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int reach = k->width + k->leaf_len + 2;

    for (int f = 0; f < k->fronds; f++) {
        int v = frond_variant(slot, f);
        int len = seg_len_of(p, k, v);
        int rx = root_x_of(p, k, v);

        for (int i = 0; i < k->segs; i++) {
            int ai = a[f * k->segs + i], bi = b[f * k->segs + i];
            int aj = i ? a[f * k->segs + i - 1] : 0;    /* the segment's foot */
            int bj = i ? b[f * k->segs + i - 1] : 0;

            if (ai == bi && aj == bj)
                continue;
            int x0 = rx + min4(ai, bi, aj, bj) - reach;
            int x1 = rx + max4(ai, bi, aj, bj) + reach;
            int y1 = p->y - i * len;

            rd_dirty_rect(x0 - view_x, y1 - len - 1, x1 - x0 + 1, len + 2);
        }
    }
}

void plants_update(int view_x, uint32_t tick)
{
    for (int kind = 0; kind < PLANT_KINDS; kind++) {
        const PlantKind *k = &PLANT_KINDS_TAB[kind];
        int rate = PLANT_RATE[details[kind] > 0 && details[kind] < 4 ? details[kind] : 3];

        if (k->fronds == 0)
            continue;                       /* moss never moves             */
        for (int i = 0; i < PLANT_SLOTS[kind]; i++) {
            Plant *p = &plants[PLANT_FIRST[kind] + i];
            int8_t now[PLANT_POSE_MAX];

            if (!p->live || (tick + (uint32_t)i) % (uint32_t)rate != 0)
                continue;
            compute_pose(p, kind, i, now);
            mark_changes(p, kind, i, p->pose, now, view_x);
            for (int n = 0; n < k->fronds * k->segs; n++)
                p->pose[n] = now[n];
        }
    }
}

/* ===================================================================== */
/*  Settings                                                              */
/* ===================================================================== */
void plants_apply_settings(int view_x)
{
    for (int kind = 0; kind < PLANT_KINDS; kind++) {
        int n = settings_count(PLANT_ROW[kind]);
        int det = settings_detail(PLANT_ROW[kind]);

        if (det != details[kind]) {
            for (int i = 0; i < PLANT_SLOTS[kind]; i++) {
                Plant *p = &plants[PLANT_FIRST[kind] + i];
                if (p->live)
                    mark_plant(p, kind, view_x);
            }
            details[kind] = det;
        }
        for (int i = 0; i < PLANT_SLOTS[kind]; i++) {
            int slot = PLANT_FIRST[kind] + i;
            Plant *p = &plants[slot];

            if (i < n && !p->live) {
                p->x = PLANT_X[slot];
                p->pct = PLANT_KINDS_TAB[kind].fronds ?
                    PLANT_HEIGHT_PCT[(i * 5 + kind * 3) & (PLANT_HEIGHT_N - 1)] : 100;
                p->y = (int16_t)(tank_sand_top(p->x) + PLANT_ROOT_SINK);
                compute_pose(p, kind, i, p->pose);
                p->live = 1;
                mark_plant(p, kind, view_x);
            } else if (i >= n && p->live) {
                mark_plant(p, kind, view_x);
                p->live = 0;
            }
        }
    }
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
/* a frond: segment after segment, a run of short horizontal lines */
static void draw_frond(Canvas *c, const Plant *p, int kind, int slot, int f,
                       int det, int view_x)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int v = frond_variant(slot, f);
    int len = seg_len_of(p, k, v);
    int rx = root_x_of(p, k, v) - view_x;
    const int8_t *pose = &p->pose[f * k->segs];

    for (int i = 0; i < k->segs; i++) {
        int xb = rx + (i ? pose[i - 1] : 0);        /* foot of the segment */
        int xt = rx + pose[i];                      /* top of the segment  */
        int w = 1;

        if (det >= 2)
            w = k->width - (k->width - 1) * i / k->segs;   /* tapers       */
        uint16_t lc = det >= 3 ? k->hi : k->col;
        int ll = k->leaf_len - (3 * k->leaf_len / 4) * i / k->segs;   /* shorter
                                                                       * up the frond */

        for (int r = 0; r < len; r++) {
            int y = p->y - i * len - 1 - r;
            int x = xb + (xt - xb) * (r + 1) / len;

            cv_hline(c, x - w / 2, y, w, k->col);
            if (det >= 3 && w >= 2) {
                cv_pixel(c, x - w / 2, y, k->hi);
                cv_pixel(c, x - w / 2 + w - 1, y, k->lo);
            }
            if (det >= 2 && k->leaf == 1 && i >= 1 && r % 3 == 1) {
                cv_hline(c, x - w / 2 - ll, y, ll, lc);     /* leaflets,     */
                cv_hline(c, x - w / 2 + w, y, ll, lc);      /* both sides    */
            }
        }
        if (det >= 2 && k->leaf == 2 && (i & 1) != 0 && i >= 3) {
            int xm = (xb + xt) / 2;             /* a leaf, sides in turn */
            int ym = p->y - i * len - len / 2;
            int side = (i & 2) ? 1 : -1;

            cv_rect(c, side > 0 ? xm + 2 : xm - 4, ym - 1, 3, 2, lc);
        }
    }
}

static void draw_moss(Canvas *c, const Plant *p, int slot, int det, int view_x)
{
    const PlantKind *k = &PLANT_KINDS_TAB[PL_MOSS];
    int cx = p->x - view_x;

    for (int d = 0; d < MOSS_DOMES; d++) {
        int dx = MOSS_DOME[d][0];
        int rx = MOSS_DOME[d][1];
        int h = MOSS_DOME[d][2] + ((slot + d) & 1);

        for (int r = -2; r < h; r++) {
            int y = p->y - r;
            int w = dome_half(rx, h, r < 0 ? 0 : r);
            uint16_t col = k->col;

            if (det >= 3 && r < 1)
                col = k->lo;
            else if (det >= 3 && r == h - 1)
                col = k->hi;
            cv_hline(c, cx + dx - w, y, 2 * w + 1, col);
            if (det >= 2 && r >= 1) {               /* a few lighter dots   */
                int sx = (r * 7 + slot * 5 + d * 11) % (2 * w + 1) - w;

                cv_pixel(c, cx + dx + sx, y, k->hi);
            }
        }
    }
}

void plants_compose(Canvas *c, int view_x, int layer)
{
    for (int kind = 0; kind < PLANT_KINDS; kind++) {
        const PlantKind *k = &PLANT_KINDS_TAB[kind];
        int det = details[kind];

        for (int i = 0; i < PLANT_SLOTS[kind]; i++) {
            int slot = PLANT_FIRST[kind] + i;
            const Plant *p = &plants[slot];
            int cx = p->x - view_x;

            if (!p->live || PLANT_LAYER[slot] != layer)
                continue;
            if (!cv_overlaps(c, cx - k->box_hx, p->y - box_hy_of(p, k),
                             cx + k->box_hx, p->y + PLANT_ROOT_SINK))
                continue;
            if (k->fronds == 0)
                draw_moss(c, p, i, det, view_x);
            else
                for (int f = 0; f < k->fronds; f++)
                    draw_frond(c, p, kind, i, f, det, view_x);
        }
    }
}
