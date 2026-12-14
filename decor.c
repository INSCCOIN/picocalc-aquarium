/*
 * decor.c - the decor (see decor.h). Portable C, integer only.
 *
 * A rock is a few rounded domes side by side; a brain coral a dome with
 * winding grooves; a branching coral a little tree of forks fixed by its
 * place; a shipwreck a long hull lying tilted on the sand with a broken
 * mast; a vent a short chimney. The detail level adds shading (2), then the
 * small things: speckles and crusts, grooves, rust and portholes (3).
 *
 * Author: Thomas Dzubin (the aquarium's decor); the ocean rework builds on it.
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "decor.h"
#include "fixmath.h"
#include "layout.h"
#include "render.h"
#include "settings.h"
#include "tank.h"
#include "world.h"

typedef struct {
    int16_t x, y;                   /* world position of the foot              */
    uint8_t live;
} Decor;

static Decor    decor[LAYOUT_MAX];
static int      details[LAYOUT_KINDS];
static uint32_t built_gen;
static int      vent_list[VENTS_MAX], vents;
static int      perch_list[PERCH_MAX], perches;
static int      cave_list[CAVE_MAX], caves;
static int      coral_list[BRAIN_MAX + BRANCH_MAX], corals;

static uint8_t rock_w[3][3][2][ROCK_ROWS_MAX];
static int     rock_w_made;

static void make_rock_widths(void)
{
    for (int s = 0; s < 3; s++)
        for (int k = 0; k < ROCK_DOME_COUNT[s]; k++)
            for (int tall = 0; tall < 2; tall++) {
                int rx = ROCK_DOME[s][k][1];
                int h = ROCK_DOME[s][k][2] + tall;

                for (int r = 0; r < h; r++)
                    rock_w[s][k][tall][r] = (uint8_t)dome_half(rx, h, r);
            }
    rock_w_made = 1;
}

static int is_decor(int kind)
{
    return kind >= LK_BRAIN;
}

/* ===================================================================== */
/*  Size and place                                                        */
/* ===================================================================== */
static void box_of(const LayoutDef *it, int *hx, int *h)
{
    int v = it->variant & 3;

    switch (it->kind) {
    case LK_ROCK:   *hx = ROCK_BOX_HX[v % 3]; *h = ROCK_BOX_H[v % 3]; break;
    case LK_BRAIN:  *hx = BRAIN_RX[v] + 2;    *h = BRAIN_H[v] + 3;    break;
    case LK_BRANCH: *hx = BRANCH_BOX_HX;      *h = BRANCH_BOX_H;      break;
    case LK_WRECK:  *hx = WRECK_BOX_HX;       *h = WRECK_BOX_H;       break;
    case LK_CAVE:   *hx = CAVE_HX[v] + 2;     *h = CAVE_H[v] + 3;     break;
    default:        *hx = VENT_HX + 2;        *h = VENT_H + 3;        break;
    }
}

static int foot_under(int x, int hx)
{
    int low = 0;

    for (int dx = -hx; dx <= hx; dx += 2) {
        int top = tank_sand_top(x + dx);

        if (top > low)
            low = top;
    }
    return low + DECOR_SINK;
}

static void mark_decor(const Decor *d, const LayoutDef *it)
{
    int hx, h;

    box_of(it, &hx, &h);
    rd_dirty_world(d->x - hx, d->y - h, 2 * hx + 1, h + 3);
}

static void make_lists(void)
{
    vents = perches = caves = corals = 0;
    for (int i = 0; i < layout_count(); i++) {
        int kind = layout_item(i)->kind;

        if (!decor[i].live)
            continue;
        if (kind == LK_VENT && vents < VENTS_MAX)
            vent_list[vents++] = i;
        if (kind == LK_CAVE && caves < CAVE_MAX)
            cave_list[caves++] = i;
        if ((kind == LK_BRAIN || kind == LK_BRANCH) &&
            corals < BRAIN_MAX + BRANCH_MAX)
            coral_list[corals++] = i;
        if ((kind == LK_ROCK || kind == LK_BRAIN) && perches < PERCH_MAX)
            perch_list[perches++] = i;
    }
}

/* ===================================================================== */
/*  Settings and layout                                                   */
/* ===================================================================== */
static void bring_in(int i)
{
    const LayoutDef *it = layout_item(i);
    Decor *d = &decor[i];
    int hx, h;

    box_of(it, &hx, &h);
    d->x = it->x;
    d->y = (int16_t)foot_under(d->x, it->kind == LK_WRECK ? hx / 2 : hx);
    d->live = 1;
    mark_decor(d, it);
}

void decor_apply_settings(void)
{
    if (!rock_w_made)
        make_rock_widths();
    if (built_gen != layout_generation()) {
        decor_rebuild();
        return;
    }
    for (int kind = LK_BRAIN; kind < LAYOUT_KINDS; kind++) {
        int det = settings_detail(LAYOUT_ROW[kind]);

        if (det != details[kind]) {
            details[kind] = det;
            for (int i = 0; i < layout_count(); i++)
                if (decor[i].live && layout_item(i)->kind == kind)
                    mark_decor(&decor[i], layout_item(i));
        }
    }
    for (int i = 0; i < layout_count(); i++) {
        const LayoutDef *it = layout_item(i);
        int want = is_decor(it->kind) && layout_shown(i);

        if (want && !decor[i].live) {
            bring_in(i);
        } else if (!want && decor[i].live) {
            mark_decor(&decor[i], it);
            decor[i].live = 0;
        }
    }
    make_lists();
}

void decor_rebuild(void)
{
    if (!rock_w_made)
        make_rock_widths();
    for (int i = 0; i < LAYOUT_MAX; i++)
        decor[i].live = 0;
    built_gen = layout_generation();
    for (int kind = 0; kind < LAYOUT_KINDS; kind++)
        details[kind] = settings_detail(LAYOUT_ROW[kind]);
    for (int i = 0; i < layout_count(); i++)
        if (is_decor(layout_item(i)->kind) && layout_shown(i))
            bring_in(i);
    make_lists();
    rd_dirty_all();
}

/* ===================================================================== */
/*  Asked by others                                                       */
/* ===================================================================== */
int decor_vent_count(void)
{
    return vents;
}

void decor_vent(int i, int *x, int *y)
{
    const Decor *d = &decor[vent_list[i % (vents ? vents : 1)]];

    *x = d->x;
    *y = d->y - VENT_LIFT;
}

int decor_coral_count(void)
{
    return corals;
}

void decor_coral(int i, int *x, int *y)
{
    const Decor *d = &decor[coral_list[i % (corals ? corals : 1)]];

    *x = d->x;
    *y = d->y - (layout_item(coral_list[i % (corals ? corals : 1)])->kind == LK_BRAIN
                 ? 8 : 16);
}

int decor_eel_home(int n, int *x, int *y, int *dir)
{
    int wrecks = 0, rocks = 0;

    for (int i = 0; i < layout_count(); i++) {
        if (!decor[i].live)
            continue;
        wrecks += layout_item(i)->kind == LK_WRECK;
        rocks += layout_item(i)->kind == LK_ROCK;
    }
    for (int i = 0; i < layout_count(); i++) {
        const LayoutDef *it = layout_item(i);

        if (!decor[i].live || it->kind != LK_WRECK)
            continue;
        if (n-- == 0) {
            int flip = it->variant & 1 ? -1 : 1;

            *x = decor[i].x + flip * WRECK_HOLE_X;
            *y = decor[i].y - WRECK_HOLE_UP;
            *dir = -flip;
            return 1;
        }
    }
    for (int i = 0; i < layout_count(); i++) {      /* no wreck: a rock */
        const LayoutDef *it = layout_item(i);

        if (!decor[i].live || it->kind != LK_ROCK || (it->variant % 3) == 0)
            continue;
        if (n-- == 0) {
            *x = decor[i].x + ROCK_BOX_HX[it->variant % 3] / 2;
            *y = decor[i].y - 5;
            *dir = 1;
            return 1;
        }
    }
    (void)wrecks;
    (void)rocks;
    return 0;
}

int decor_cave_count(void)
{
    return caves;
}

void decor_cave(int i, int *x, int *y, int *hx, int *h)
{
    int k = cave_list[i % (caves ? caves : 1)];
    int v = layout_item(k)->variant & 3;

    *x = decor[k].x + CAVE_IN_X[v];
    *y = decor[k].y;
    *hx = CAVE_IN_HX[v];
    *h = CAVE_IN_H[v];
}

int decor_perch_count(void)
{
    return perches;
}

void decor_perch(int i, int *x, int *y)
{
    int k = perch_list[i % (perches ? perches : 1)];
    const LayoutDef *it = layout_item(k);
    const Decor *d = &decor[k];
    int v = it->variant & 3;

    if (it->kind == LK_BRAIN) {
        *x = d->x;
        *y = d->y - BRAIN_H[v];
    } else {
        int s = v % 3;

        *x = d->x + ROCK_DOME[s][0][0];
        *y = d->y - ROCK_DOME[s][0][2] - ((k + 0) & 1);
    }
}

/* ===================================================================== */
/*  Rocks                                                                 */
/* ===================================================================== */
static void draw_rock(Canvas *c, const Decor *d, int i, int v, int det, int shift)
{
    int size = v % 3;
    const DecorPal *pal = &ROCK_PAL[i & 1];
    int cx = d->x + shift;

    for (int k = 0; k < ROCK_DOME_COUNT[size]; k++) {
        int dx = ROCK_DOME[size][k][0];
        int tall = (i + k) & 1;
        int h = ROCK_DOME[size][k][2] + tall;

        for (int r = 0; r < h; r++) {
            int y = d->y - r;

            if (y < c->y || y >= c->y + c->h)
                continue;
            int w = rock_w[size][k][tall][r];
            int x0 = cx + dx - w;
            int len = 2 * w + 1;

            cv_hline(c, x0, y, len, pal->col);
            if (det >= 2) {
                if (r < 2)
                    cv_hline(c, x0, y, len, pal->lo);
                else if (r >= h - 2)
                    cv_hline(c, x0 + len / 4, y, len / 2, pal->hi);
            }
            if (det >= 3 && r >= 2) {
                cv_pixel(c, x0, y, pal->hi);
                cv_pixel(c, x0 + len - 1, y, pal->lo);
                if ((r * 5 + i * 3 + k * 7) % 6 == 0)
                    cv_pixel(c, x0 + 2 + (r * 3 + i) % (len > 5 ? len - 4 : 1),
                             y, pal->lo);
                if ((r * 7 + i * 5 + k * 3) % 9 == 0)     /* a crust of life */
                    cv_hline(c, x0 + 1 + (r * 11 + i) % (len > 4 ? len - 3 : 1),
                             y, 2, ENCRUST_COLS[(r + i + k) & 3]);
            }
        }
    }
}

/* ===================================================================== */
/*  Brain coral                                                           */
/* ===================================================================== */
static void draw_brain(Canvas *c, const Decor *d, int i, int v, int det, int shift)
{
    const DecorPal *pal = &BRAIN_PAL[v];
    int rx = BRAIN_RX[v], h = BRAIN_H[v];
    int cx = d->x + shift;

    for (int r = 0; r < h; r++) {
        int y = d->y - r;

        if (y < c->y || y >= c->y + c->h)
            continue;
        int w = dome_half(rx, h, r);

        cv_hline(c, cx - w, y, 2 * w + 1, pal->col);
        if (det >= 2) {
            cv_pixel(c, cx - w, y, pal->hi);
            cv_pixel(c, cx + w, y, pal->lo);
            if (r < 2)
                cv_hline(c, cx - w, y, 2 * w + 1, pal->lo);
            else if (r >= h - 3)
                cv_hline(c, cx - w / 2, y, w, pal->hi);
        }
        if (det >= 3 && r >= 2 && r < h - 1) {
            /* winding grooves: a wavy line every few rows */
            for (int x = -w + 1; x < w; x++) {
                int wave = sin_q8(x * 24 + r * 40 + i * 50) >> 7;     /* -2..2 */

                if (((r + wave) % 4) == 0)
                    cv_pixel(c, cx + x, y, pal->lo);
            }
        }
    }
}

/* ===================================================================== */
/*  Branching coral                                                       */
/* ===================================================================== */
static void branch(Canvas *c, int x, int y, int ang, int len, int depth,
                   uint32_t seed, int det, const DecorPal *pal)
{
    /* ang: 0 straight up, units of 1/64 of a turn, + to the right */
    int dx = sin_q8(ang * 4) * len / 256;
    int dy = -(sin_q8(ang * 4 + 64) * len / 256);
    int x1 = x + dx, y1 = y + dy;
    int thick = depth >= 2 ? 2 : 1;

    for (int t = 0; t < thick; t++)
        cv_line(c, x + t, y, x1 + t, y1, pal->col);
    if (det >= 2 && thick == 2)
        cv_line(c, x, y, x1, y1, pal->lo);
    if (depth <= 1) {
        if (det >= 2) {
            cv_pixel(c, x1, y1 - 1, pal->hi);           /* the growing tip */
            cv_pixel(c, x1 + 1, y1, pal->hi);
        }
        return;
    }
    seed = seed * 1103515245u + 12345u;
    int spread = 6 + (int)((seed >> 16) % 6);
    int l2 = len * (70 + (int)((seed >> 8) % 25)) / 100;

    branch(c, x1, y1, ang - spread, l2, depth - 1, seed ^ 0x55u, det, pal);
    branch(c, x1, y1, ang + spread, l2, depth - 1, seed ^ 0xAAu, det, pal);
}

static void draw_branch(Canvas *c, const Decor *d, int i, int v, int det, int shift)
{
    const DecorPal *pal = &BRANCH_PAL[v];
    uint32_t seed = (uint32_t)(d->x * 7 + i * 131 + 1);

    branch(c, d->x + shift - 6, d->y, -3, BRANCH_LEN, BRANCH_DEPTH, seed, det, pal);
    branch(c, d->x + shift + 5, d->y, 4, BRANCH_LEN - 2, BRANCH_DEPTH - 1,
           seed * 3, det, pal);
}

/* ===================================================================== */
/*  Shipwreck                                                             */
/* ===================================================================== */
static void draw_wreck(Canvas *c, const Decor *d, int v, int det, int shift)
{
    int flip = v & 1 ? -1 : 1;              /* the bow's side            */
    int cx = d->x + shift;
    int base = d->y;

    /* the hull: column by column, rounded at the bottom, its deck rising to
     * the bow; the stern end is broken off */
    for (int u = -WRECK_HALF; u <= WRECK_HALF; u++) {
        int x = cx + flip * u;

        if (x < c->x - 1 || x > c->x + c->w)
            continue;
        int t = (u + WRECK_HALF) * 256 / (2 * WRECK_HALF);     /* 0 stern, 256 bow */
        int deck = base - WRECK_H - WRECK_TILT * t / 256;
        int keel = base;
        int bow = u > WRECK_HALF - 30 ? (u - (WRECK_HALF - 30)) : 0;

        keel -= bow * bow / 30;                 /* the bow curves up     */
        deck += (u < -WRECK_HALF + 14) ? ((u * 7 + 300) % 9) : 0;   /* broken */
        if (keel <= deck)
            continue;
        cv_vline(c, x, deck, keel - deck, WRECK_PAL.col);
        if (det >= 2) {
            cv_pixel(c, x, deck, WRECK_PAL.hi);
            cv_pixel(c, x, deck + 1, WRECK_PAL.hi);
            cv_vline(c, x, keel - 6, 6, WRECK_PAL.lo);
            if (u % 12 == 0)                    /* planks                */
                cv_vline(c, x, deck + 3, keel - deck - 9, WRECK_PAL.lo);
        }
        if (det >= 3) {
            if ((u * 13 + 7) % 23 < 3)          /* rust and weed         */
                cv_vline(c, x, deck + 4 + (u & 7), 5, WRECK_RUST);
            if ((u * 5) % 17 < 2)
                cv_vline(c, x, deck, 3, WRECK_MOSS);
            cv_pixel(c, x, deck + 14, WRECK_PAL.lo);   /* a rail line */
        }
    }

    /* the eel's hole and the portholes */
    int hx = cx + flip * WRECK_HOLE_X, hy = base - WRECK_HOLE_UP;
    cv_ellipse(c, hx, hy, WRECK_HOLE_R + 2, WRECK_HOLE_R, WRECK_DARK);
    if (det >= 2)
        for (int k = 0; k < 4; k++) {
            int px = cx + flip * (-10 + k * 20);
            int t = (-10 + k * 20 + WRECK_HALF) * 256 / (2 * WRECK_HALF);
            int py = base - WRECK_H + 14 - WRECK_TILT * t / 256;

            cv_ellipse(c, px, py, 3, 3, det >= 3 ? WRECK_PAL.hi : WRECK_DARK);
            if (det >= 3)
                cv_ellipse(c, px, py, 2, 2, WRECK_DARK);
        }

    /* the broken mast, leaning back */
    int mx = cx + flip * WRECK_MAST_X;
    int t = (WRECK_MAST_X + WRECK_HALF) * 256 / (2 * WRECK_HALF);
    int my = base - WRECK_H - WRECK_TILT * t / 256;
    for (int k = 0; k < WRECK_MAST_H; k++) {
        int lean = -flip * k / 4;

        cv_hline(c, mx + lean - 1, my - k, 4, WRECK_PAL.col);
        if (det >= 2)
            cv_pixel(c, mx + lean - 1, my - k, WRECK_PAL.hi);
        if (k == WRECK_MAST_H * 2 / 3)          /* a broken yard        */
            cv_hline(c, mx + lean - 14, my - k, 28, WRECK_PAL.lo);
    }
}

/* ===================================================================== */
/*  Caves                                                                 */
/* ===================================================================== */
static void draw_cave(Canvas *c, const Decor *d, int i, int v, int det, int shift)
{
    const DecorPal *pal = &ROCK_PAL[(i + 1) & 1];
    int hx = CAVE_HX[v], h = CAVE_H[v];
    int ihx = CAVE_IN_HX[v], ih = CAVE_IN_H[v];
    int cx = d->x + shift, ox = cx + CAVE_IN_X[v];

    for (int r = 0; r < h; r++) {
        int y = d->y - r;

        if (y < c->y || y >= c->y + c->h)
            continue;
        int w = dome_half(hx, h, r);
        int wi = r < ih ? dome_half(ihx, ih, r) : -1;
        int x0 = cx - w, x1 = cx + w;
        uint16_t col = pal->col;
        if (wi < 0) {
            cv_hline(c, x0, y, x1 - x0 + 1, col);
        } else {
            int a = ox - wi, b = ox + wi;

            if (a > x0)
                cv_hline(c, x0, y, (a < x1 ? a : x1 + 1) - x0, col);
            if (b < x1)
                cv_hline(c, b + 1 > x0 ? b + 1 : x0, y, x1 - (b + 1 > x0 ? b + 1 : x0) + 1, col);
            if (det >= 2) {             /* the hollow: shadow, darkest up high */
                int sa = a > x0 ? a : x0, sb = b < x1 ? b : x1;
                uint16_t sh = r > ih * 2 / 3 ? CAVE_SHADOW_TOP : CAVE_SHADOW_BOT;

                if (sb >= sa)
                    cv_hline(c, sa, y, sb - sa + 1, sh);
                if (a > x0)
                    cv_pixel(c, a, y, pal->lo);
                if (b < x1)
                    cv_pixel(c, b, y, pal->lo);
            }
        }
        if (det >= 2) {
            if (r >= h - 2)
                cv_hline(c, cx - w / 2, y, w + 1, pal->hi);
            cv_pixel(c, x0, y, pal->hi);
            cv_pixel(c, x1, y, pal->lo);
            if (r == ih && wi < 0)      /* the roof's underside */
                cv_hline(c, ox - ihx / 2, y, ihx + 1, pal->lo);
        }
        if (det >= 2 && (r * 5 + i) % 4 == 0)  /* cracks and layers   */
            for (int x = x0 + 2 + (r * 3 + i) % 7; x < x1 - 2; x += 7 + (r & 3)) {
                int sa = ox - wi, sb = ox + wi;

                if (wi < 0 || x + 2 < sa || x > sb)
                    cv_hline(c, x, y, 3, pal->lo);
            }
        if (det >= 3 && (r * 7 + i * 5) % 5 == 0)       /* a crust of life */
            cv_hline(c, x0 + 2 + (r * 13 + i) % (w > 3 ? 2 * w - 4 : 1), y, 2,
                     ENCRUST_COLS[(r + i) & 3]);
    }
}

/* ===================================================================== */
/*  Vent                                                                  */
/* ===================================================================== */
static void draw_vent(Canvas *c, const Decor *d, int det, int shift)
{
    int cx = d->x + shift;

    for (int r = 0; r < VENT_H; r++) {
        int w = VENT_HX - r * (VENT_HX - 4) / VENT_H;
        int y = d->y - r;

        cv_hline(c, cx - w, y, 2 * w + 1, VENT_PAL.col);
        if (det >= 2) {
            cv_pixel(c, cx - w, y, VENT_PAL.hi);
            cv_pixel(c, cx + w, y, VENT_PAL.lo);
        }
    }
    cv_hline(c, cx - 3, d->y - VENT_H, 7, WRECK_DARK);
    cv_hline(c, cx - 2, d->y - VENT_H + 1, 5, WRECK_DARK);
}

/* ===================================================================== */
/*  Drawing                                                               */
/* ===================================================================== */
void decor_compose(Canvas *c, int shift)
{
    for (int i = 0; i < layout_count(); i++) {
        const Decor *d = &decor[i];
        const LayoutDef *it;
        int hx, h;

        if (!d->live)
            continue;
        it = layout_item(i);
        box_of(it, &hx, &h);
        if (!cv_overlaps(c, d->x + shift - hx, d->y - h, d->x + shift + hx, d->y + 2))
            continue;
        int det = details[it->kind];
        int v = it->variant & 3;

        switch (it->kind) {
        case LK_ROCK:   draw_rock(c, d, i, v, det, shift);   break;
        case LK_BRAIN:  draw_brain(c, d, i, v, det, shift);  break;
        case LK_BRANCH: draw_branch(c, d, i, v, det, shift); break;
        case LK_WRECK:  draw_wreck(c, d, v, det, shift);     break;
        case LK_CAVE:   draw_cave(c, d, i, v, det, shift);   break;
        default:        draw_vent(c, d, det, shift);         break;
        }
    }
}
