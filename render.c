/*
 * render.c - the dirty-tile screen and the drawing primitives (see render.h).
 * Portable C: the screen is reached only through plat_blit() and the font
 * only through plat_glyph().
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "platform.h"
#include "aquarium_const.h"
#include "render.h"

/* One row of tiles at most is composed at a time. */
static uint16_t run_buf[RUN_BUF_PIXELS];

/* One bit per tile, bit 0 the leftmost, one word per tile row. */
static uint16_t dirty[TILES_Y];

#define ALL_TILES_MASK ((uint16_t)((1u << TILES_X) - 1u))

void rd_init(void)
{
    rd_dirty_all();
}

void rd_dirty_all(void)
{
    for (int ty = 0; ty < TILES_Y; ty++)
        dirty[ty] = ALL_TILES_MASK;
}

void rd_dirty_rect(int x, int y, int w, int h)
{
    int x1 = x + w - 1;
    int y1 = y + h - 1;

    if (w <= 0 || h <= 0 || x1 < 0 || y1 < 0 || x >= VIEW_W || y >= VIEW_H)
        return;
    if (x < 0)
        x = 0;
    if (y < 0)
        y = 0;
    if (x1 >= VIEW_W)
        x1 = VIEW_W - 1;
    if (y1 >= VIEW_H)
        y1 = VIEW_H - 1;

    int tx0 = x / TILE_SIZE;
    int tx1 = x1 / TILE_SIZE;
    int ty0 = y / TILE_SIZE;
    int ty1 = y1 / TILE_SIZE;
    uint16_t mask = (uint16_t)(((1u << (tx1 - tx0 + 1)) - 1u) << tx0);

    for (int ty = ty0; ty <= ty1; ty++)
        dirty[ty] |= mask;
}

int rd_present(ComposeFn compose)
{
    int sent = 0;
    Canvas c;

    c.px = run_buf;
    c.h = TILE_SIZE;

    for (int ty = 0; ty < TILES_Y; ty++) {
        uint16_t m = dirty[ty];
        if (m == 0)
            continue;
        dirty[ty] = 0;

        int tx = 0;
        while (tx < TILES_X) {
            if (!((m >> tx) & 1u)) {
                tx++;
                continue;
            }
            int start = tx;
            while (tx < TILES_X && ((m >> tx) & 1u))
                tx++;

            c.x = start * TILE_SIZE;
            c.y = ty * TILE_SIZE;
            c.w = (tx - start) * TILE_SIZE;
            compose(&c);
            plat_blit(c.px, c.x, c.y, c.w, c.h);
            sent += tx - start;
        }
    }
    return sent;
}

int rd_capture(ComposeFn compose, int (*emit)(const Canvas *c))
{
    Canvas c;

    c.px = run_buf;
    c.x = 0;
    c.w = VIEW_W;
    c.h = TILE_SIZE;
    for (int ty = TILES_Y - 1; ty >= 0; ty--) {
        c.y = ty * TILE_SIZE;
        compose(&c);
        if (!emit(&c))
            return 0;
    }
    return 1;
}

/* ===================================================================== */
/*  Primitives                                                            */
/* ===================================================================== */
int cv_overlaps(const Canvas *c, int x0, int y0, int x1, int y1)
{
    return x1 >= c->x && x0 < c->x + c->w && y1 >= c->y && y0 < c->y + c->h;
}

void cv_pixel(Canvas *c, int x, int y, uint16_t col)
{
    x -= c->x;
    y -= c->y;
    if (x >= 0 && x < c->w && y >= 0 && y < c->h)
        c->px[y * c->w + x] = col;
}

void cv_hline(Canvas *c, int x, int y, int len, uint16_t col)
{
    y -= c->y;
    if (y < 0 || y >= c->h)
        return;
    x -= c->x;
    if (x < 0) {
        len += x;
        x = 0;
    }
    if (x + len > c->w)
        len = c->w - x;
    if (len <= 0)
        return;

    uint16_t *p = c->px + y * c->w + x;

    while (len-- > 0)
        *p++ = col;
}

void cv_vline(Canvas *c, int x, int y, int len, uint16_t col)
{
    x -= c->x;
    if (x < 0 || x >= c->w)
        return;
    y -= c->y;
    if (y < 0) {
        len += y;
        y = 0;
    }
    if (y + len > c->h)
        len = c->h - y;
    if (len <= 0)
        return;

    uint16_t *p = c->px + y * c->w + x;

    while (len-- > 0) {
        *p = col;
        p += c->w;
    }
}

void cv_rect(Canvas *c, int x, int y, int w, int h, uint16_t col)
{
    for (int row = 0; row < h; row++)
        cv_hline(c, x, y + row, w, col);
}

void cv_frame(Canvas *c, int x, int y, int w, int h, uint16_t col)
{
    cv_hline(c, x, y, w, col);
    cv_hline(c, x, y + h - 1, w, col);
    for (int row = 1; row < h - 1; row++) {
        cv_pixel(c, x, y + row, col);
        cv_pixel(c, x + w - 1, y + row, col);
    }
}

static int isqrt_small(int v)
{
    int r = 0;
    while ((r + 1) * (r + 1) <= v)
        r++;
    return r;
}

void cv_ellipse(Canvas *c, int cx, int cy, int rx, int ry, uint16_t col)
{
    if (!cv_overlaps(c, cx - rx, cy - ry, cx + rx, cy + ry))
        return;
    if (ry <= 0) {
        cv_hline(c, cx - rx, cy, 2 * rx + 1, col);
        return;
    }
    for (int dy = -ry; dy <= ry; dy++) {
        int half = isqrt_small(rx * rx * (ry * ry - dy * dy) / (ry * ry));
        cv_hline(c, cx - half, cy + dy, 2 * half + 1, col);
    }
}

void cv_text(Canvas *c, int x, int y, const char *s, uint16_t col)
{
    if (y + GLYPH_H <= c->y || y >= c->y + c->h)
        return;

    for (; *s; s++, x += GLYPH_W) {
        if (x + GLYPH_W <= c->x || x >= c->x + c->w)
            continue;
        const uint8_t *g = plat_glyph((unsigned char)*s);
        for (int row = 0; row < GLYPH_H; row++) {
            uint8_t bits = g[row];
            if (bits == 0)
                continue;
            for (int bit = 0; bit < GLYPH_W; bit++)
                if (bits & (0x80u >> bit))
                    cv_pixel(c, x + bit, y + row, col);
        }
    }
}
