/*
 * plants.c - the plants (see plants.h). Portable C, integer only.
 *
 * A frond is a chain of segments standing on the sand. How far each segment
 * leans sideways is the water current at the segment's own height (the tank
 * gives it), added up along the chain, so the tip moves most and a change in
 * the current ripples up the frond. A pose is nothing but those sideways
 * offsets, one per segment, in whole pixels; it is worked out again every few
 * ticks (how often is the detail level) and only the segments that moved are
 * marked for redrawing.
 *
 * Author: Thomas Dzubin (the aquarium's plants); the ocean rework builds on it.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "layout.h"
#include "plants.h"
#include "render.h"
#include "settings.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int16_t x, y;                   /* world position of the roots          */
    int8_t  pose[PLANT_POSE_MAX];   /* sideways offset of each segment's top,
                                     * frond after frond                    */
    uint8_t live;
    uint8_t pct;                    /* its height, percent of the kind's    */
} Plant;

static Plant    plants[LAYOUT_MAX];
static int      details[PLANT_KINDS] = { -1, -1, -1, -1 };
static uint32_t built_gen;

typedef char pose_fits[(3 * 24 <= PLANT_POSE_MAX && 6 * 6 <= PLANT_POSE_MAX &&
                        7 * 7 <= PLANT_POSE_MAX && 11 * 4 <= PLANT_POSE_MAX) ? 1 : -1];

static int is_plant(int kind)
{
    return kind < PLANT_KINDS;
}

/* ===================================================================== */
/*  Geometry of a frond                                                   */
/* ===================================================================== */
static int frond_variant(int item, int f)
{
    return (f + item * 3) & 7;
}

static int seg_len_of(const Plant *p, const PlantKind *k, int v)
{
    int len = k->seg_len * FROND_PCT[v] * p->pct / 10000;

    return len < 1 ? 1 : len;
}

/* the root of a frond: kelp and grass are clumps; a fan grows from one
 * point; an anemone's tentacles ring the top of its column */
static int root_x_of(const Plant *p, int kind, const PlantKind *k, int f, int v)
{
    if (kind == LK_FAN)
        return p->x;
    if (kind == LK_ANEMONE)
        return p->x + (f - k->fronds / 2) * 2;
    return p->x + FROND_ROOT_DX[v] * k->spread / 6;
}

static int root_y_of(const Plant *p, int kind)
{
    return kind == LK_ANEMONE ? p->y - ANEMONE_FOOT_H : p->y;
}

static int box_hy_of(const Plant *p, const PlantKind *k)
{
    return k->box_hy * p->pct / 100 + 4;
}

static void mark_plant(const Plant *p, int kind)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int hy = box_hy_of(p, k);

    rd_dirty_world(p->x - k->box_hx, p->y - hy, 2 * k->box_hx + 1,
                   hy + PLANT_ROOT_SINK + 2);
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
static void compute_pose(const Plant *p, int kind, int item, int8_t *out)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int level = clamp(settings_count(ROW_CURRENT), 0, CURRENT_LEVELS - 1);
    int pct = PLANT_CURRENT_PCT[level];
    int splay = kind == LK_FAN || kind == LK_ANEMONE;

    for (int f = 0; f < k->fronds; f++) {
        int v = frond_variant(item, f);
        int len = seg_len_of(p, k, v);
        int rx = root_x_of(p, kind, k, f, v);
        int ry = root_y_of(p, kind);
        int lean = splay ? SPLAY[f % 11] * k->lean / 8 : FROND_LEAN[v] * k->lean / 8;
        int32_t acc = 0;

        for (int i = 0; i < k->segs; i++) {
            int ymid = ry - i * len - len / 2;
            int off;

            acc += (int32_t)tank_current_at(rx, ymid) * k->gain / 256 * pct / 100;
            if (splay)
                off = (int)(acc >> 8) + lean * (i + 1) / k->segs;
            else
                off = (int)(acc >> 8) + lean * (i + 1) * (i + 1) / (k->segs * k->segs);
            out[f * k->segs + i] = (int8_t)clamp(off, -PLANT_BEND_MAX, PLANT_BEND_MAX);
        }
    }
}

static void mark_changes(const Plant *p, int kind, int item, const int8_t *a,
                         const int8_t *b)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int reach = k->width + k->leaf_len + 3;
    int ry = root_y_of(p, kind);

    if (kind == LK_FAN) {                   /* the net joins the fronds   */
        mark_plant(p, kind);
        return;
    }
    for (int f = 0; f < k->fronds; f++) {
        int v = frond_variant(item, f);
        int len = seg_len_of(p, k, v);
        int rx = root_x_of(p, kind, k, f, v);

        for (int i = 0; i < k->segs; i++) {
            int ai = a[f * k->segs + i], bi = b[f * k->segs + i];
            int aj = i ? a[f * k->segs + i - 1] : 0;
            int bj = i ? b[f * k->segs + i - 1] : 0;

            if (ai == bi && aj == bj)
                continue;
            int x0 = rx + min4(ai, bi, aj, bj) - reach;
            int x1 = rx + max4(ai, bi, aj, bj) + reach;
            int y1 = ry - i * len;

            rd_dirty_world(x0, y1 - len - reach, x1 - x0 + 1, len + reach + 2);
        }
    }
}

void plants_update(uint32_t tick)
{
    for (int i = 0; i < layout_count(); i++) {
        Plant *p = &plants[i];
        int kind = layout_item(i)->kind;

        if (!p->live || !is_plant(kind))
            continue;
        int det = details[kind];
        int rate = PLANT_RATE[det > 0 && det < 4 ? det : 3];
        const PlantKind *k = &PLANT_KINDS_TAB[kind];
        int8_t now[PLANT_POSE_MAX];

        if ((tick + (uint32_t)i) % (uint32_t)rate != 0)
            continue;
        compute_pose(p, kind, i, now);
        mark_changes(p, kind, i, p->pose, now);
        for (int n = 0; n < k->fronds * k->segs; n++)
            p->pose[n] = now[n];
    }
}

/* ===================================================================== */
/*  Settings and layout                                                   */
/* ===================================================================== */
static void bring_in(int i)
{
    const LayoutDef *it = layout_item(i);
    Plant *p = &plants[i];

    p->x = it->x;
    p->pct = PLANT_HEIGHT_PCT[(i * 5 + it->variant * 3) & (PLANT_HEIGHT_N - 1)];
    if (it->kind == LK_ANEMONE || it->kind == LK_FAN)
        p->pct = 100;
    p->y = (int16_t)(tank_sand_top(p->x) + PLANT_ROOT_SINK);
    compute_pose(p, it->kind, i, p->pose);
    p->live = 1;
    mark_plant(p, it->kind);
}

void plants_apply_settings(void)
{
    if (built_gen != layout_generation()) {
        plants_rebuild();
        return;
    }
    for (int kind = 0; kind < PLANT_KINDS; kind++) {
        int det = settings_detail(LAYOUT_ROW[kind]);

        if (det != details[kind]) {
            details[kind] = det;
            for (int i = 0; i < layout_count(); i++)
                if (plants[i].live && layout_item(i)->kind == kind)
                    mark_plant(&plants[i], kind);
        }
    }
    for (int i = 0; i < layout_count(); i++) {
        int kind = layout_item(i)->kind;
        int want = is_plant(kind) && layout_shown(i);

        if (want && !plants[i].live) {
            bring_in(i);
        } else if (!want && plants[i].live) {
            mark_plant(&plants[i], kind);
            plants[i].live = 0;
        }
    }
}

void plants_rebuild(void)
{
    for (int i = 0; i < LAYOUT_MAX; i++)
        plants[i].live = 0;
    built_gen = layout_generation();
    for (int kind = 0; kind < PLANT_KINDS; kind++)
        details[kind] = settings_detail(LAYOUT_ROW[kind]);
    for (int i = 0; i < layout_count(); i++)
        if (is_plant(layout_item(i)->kind) && layout_shown(i))
            bring_in(i);
    rd_dirty_all();
}

/* ===================================================================== */
/*  Asked by others                                                       */
/* ===================================================================== */
int plants_pick_stem(uint32_t r)
{
    int n = 0;

    for (int i = 0; i < layout_count(); i++) {
        int kind = layout_item(i)->kind;
        n += plants[i].live && (kind == LK_KELP || kind == LK_SEAGRASS);
    }
    if (n == 0)
        return -1;
    int pick = (int)(r % (uint32_t)n);
    for (int i = 0; i < layout_count(); i++) {
        int kind = layout_item(i)->kind;
        if (plants[i].live && (kind == LK_KELP || kind == LK_SEAGRASS) && pick-- == 0)
            return i;
    }
    return -1;
}

int plants_stem_at(int item, int frac, int *x, int *y)
{
    if (item < 0 || item >= layout_count() || !plants[item].live)
        return 0;
    int kind = layout_item(item)->kind;
    if (kind != LK_KELP && kind != LK_SEAGRASS)
        return 0;

    const Plant *p = &plants[item];
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int v = frond_variant(item, 0);
    int len = seg_len_of(p, k, v);
    int seg = clamp(frac * k->segs / 256, 0, k->segs - 1);

    *x = root_x_of(p, kind, k, 0, v) + p->pose[seg];
    *y = p->y - seg * len - len / 2;
    return 1;
}

int plants_anemone(int n, int *x, int *y)
{
    int total = 0;

    for (int i = 0; i < layout_count(); i++)
        total += plants[i].live && layout_item(i)->kind == LK_ANEMONE;
    if (total == 0)
        return 0;
    n %= total;
    for (int i = 0; i < layout_count(); i++) {
        if (plants[i].live && layout_item(i)->kind == LK_ANEMONE && n-- == 0) {
            *x = plants[i].x;
            *y = plants[i].y - ANEMONE_FOOT_H - 8;
            return 1;
        }
    }
    return 0;
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
/* a kelp blade: a long leaf from the stipe, rising outward, with a float */
static void kelp_blade(Canvas *c, int x, int y, int side, int ll, int det,
                       const DecorPal *pal)
{
    for (int j = 0; j < ll; j++) {
        int bx = x + side * (2 + j / 2);
        int by = y - j;
        int w = j < ll / 3 ? 3 : (j < 2 * ll / 3 ? 3 : 2);

        cv_hline(c, side > 0 ? bx : bx - w + 1, by, w, det >= 3 && j > ll / 2 ? pal->hi : pal->col);
    }
    if (det >= 3) {
        cv_pixel(c, x + side * 2, y + 1, COL_KELP_FLOAT);
        cv_pixel(c, x + side * 3, y + 1, COL_KELP_FLOAT);
        cv_pixel(c, x + side * 2, y + 2, COL_KELP_FLOAT);
    }
}

static void draw_frond(Canvas *c, const Plant *p, int kind, int item, int f,
                       int det, int shift, const DecorPal *pal)
{
    const PlantKind *k = &PLANT_KINDS_TAB[kind];
    int v = frond_variant(item, f);
    int len = seg_len_of(p, k, v);
    int rx = root_x_of(p, kind, k, f, v) + shift;
    int ry = root_y_of(p, kind);
    const int8_t *pose = &p->pose[f * k->segs];
    int cy0 = c->y, cy1 = c->y + c->h;

    for (int i = 0; i < k->segs; i++) {
        int ytop = ry - (i + 1) * len;
        int ybot = ry - i * len;

        if (ybot < cy0 - k->leaf_len - 2 || ytop > cy1 + 2)
            continue;                       /* not in this canvas         */
        int xb = rx + (i ? pose[i - 1] : 0);
        int xt = rx + pose[i];
        int w = 1;

        if (det >= 2)
            w = k->width - (k->width - 1) * i / k->segs;
        uint16_t col = pal->col;

        for (int r = 0; r < len; r++) {
            int y = ybot - 1 - r;
            int x = xb + (xt - xb) * (r + 1) / len;

            if (y < cy0 || y >= cy1)
                continue;
            if (kind == LK_ANEMONE && det >= 2 && i == k->segs - 1 && r >= len - 2)
                col = pal->hi;              /* glowing tips               */
            cv_hline(c, x - w / 2, y, w, col);
            if (det >= 3 && w >= 2) {
                cv_pixel(c, x - w / 2, y, pal->hi);
                cv_pixel(c, x - w / 2 + w - 1, y, pal->lo);
            }
        }
        if (det >= 2 && k->leaf == LEAF_KELP && i >= 2 && (i & 1) == 0) {
            int side = ((i >> 1) + f) & 1 ? 1 : -1;
            int ll = k->leaf_len - k->leaf_len / 3 * i / k->segs;

            kelp_blade(c, xt, ytop + len / 2, side, ll, det, pal);
        }
    }
}

/* a sea fan's net: short cross lines between neighbouring fronds */
static void fan_net(Canvas *c, const Plant *p, int item, int shift,
                    const DecorPal *pal)
{
    const PlantKind *k = &PLANT_KINDS_TAB[LK_FAN];

    /* the fronds from left to right (see SPLAY): join each to the next */
    static const uint8_t order[7] = { 0, 2, 4, 6, 5, 3, 1 };   /* left to right */
    for (int j = 0; j + 1 < 7; j++) {
        int fa = order[j], fb = order[j + 1];
        int va = frond_variant(item, fa), vb = frond_variant(item, fb);
        int la = seg_len_of(p, k, va), lb = seg_len_of(p, k, vb);

        for (int i = 1; i < k->segs; i += 2) {
            int xa = p->x + shift + p->pose[fa * k->segs + i];
            int xb = p->x + shift + p->pose[fb * k->segs + i];
            int ya = p->y - (i + 1) * la, yb = p->y - (i + 1) * lb;

            cv_line(c, xa, ya, xb, yb, pal->lo);
        }
    }
}

static void draw_anemone_foot(Canvas *c, const Plant *p, int shift, int det,
                              const DecorPal *pal)
{
    for (int r = 0; r < ANEMONE_FOOT_H; r++) {
        int w = ANEMONE_FOOT_W + (r < 2 ? 2 : 0) + (r >= ANEMONE_FOOT_H - 2 ? 3 : 0);
        int y = p->y - r;

        cv_hline(c, p->x + shift - w, y, 2 * w + 1, det >= 3 ? COL_ANEMONE_FOOT : pal->lo);
    }
    if (det >= 2)          /* the mouth, a dark line across the crown   */
        cv_hline(c, p->x + shift - 5, p->y - ANEMONE_FOOT_H, 11, pal->lo);
}

void plants_compose(Canvas *c, int shift, int layer)
{
    for (int i = 0; i < layout_count(); i++) {
        const Plant *p = &plants[i];
        const LayoutDef *it = layout_item(i);
        int kind = it->kind;

        if (!p->live || !is_plant(kind) || it->layer != layer)
            continue;
        const PlantKind *k = &PLANT_KINDS_TAB[kind];
        int cx = p->x + shift;

        if (!cv_overlaps(c, cx - k->box_hx, p->y - box_hy_of(p, k),
                         cx + k->box_hx, p->y + PLANT_ROOT_SINK))
            continue;
        const DecorPal *pal = &PLANT_PAL[kind][it->variant & 3];
        int det = details[kind];

        if (kind == LK_ANEMONE)
            draw_anemone_foot(c, p, shift, det, pal);
        for (int f = 0; f < k->fronds; f++)
            draw_frond(c, p, kind, i, f, det, shift, pal);
        if (kind == LK_FAN && det >= 3)
            fan_net(c, p, i, shift, pal);
    }
}
