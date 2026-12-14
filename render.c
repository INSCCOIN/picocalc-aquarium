/*
 * render.c - the dirty-tile screen and the drawing primitives (see render.h).
 * Portable C: the screen is reached only through plat_blit*() and the font
 * only through plat_glyph().
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "platform.h"
#include "aquarium_const.h"
#include "render.h"

/* One row of tiles at most is composed at a time; two buffers, so one can be
 * sent by the second core while the other is drawn. */
static uint16_t run_buf[2][RUN_BUF_PIXELS];
static int      next_buf;
static int      async_on;

/* One bit per tile, bit 0 the leftmost, one word per tile row. */
static uint32_t dirty[TILES_Y_MAX];
static int      tile = TILE_SMALL;
static int      tiles_x = VIEW_W / TILE_SMALL, tiles_y = VIEW_H / TILE_SMALL;
static int      org_x, org_y;

/* Zoom: a world pixel is zin / zout screen pixels. Zoomed in, a tile's
 * world is composed small in the scratch buffer and each pixel drawn as a
 * zin x zin block; zoomed out, it is composed large, a strip at a time,
 * and each zout x zout block averaged into one pixel. */
static const uint8_t ZOOM_IN[ZOOM_LEVELS]  = ZOOM_IN_TAB;
static const uint8_t ZOOM_OUT[ZOOM_LEVELS] = ZOOM_OUT_TAB;
static int      zoom = ZOOM_DEFAULT, zin = 1, zout = 1;
static uint16_t scratch[ZOOM_SCRATCH_PIXELS];
static ComposeFn world_fn;

void rd_init(void)
{
    rd_dirty_all();
}

void rd_dirty_all(void)
{
    uint32_t all = tiles_x >= 32 ? 0xFFFFFFFFu : ((1u << tiles_x) - 1u);

    for (int ty = 0; ty < TILES_Y_MAX; ty++)
        dirty[ty] = ty < tiles_y ? all : 0;
}

void rd_set_origin(int ox, int oy)
{
    if (ox != org_x || oy != org_y) {
        org_x = ox;
        org_y = oy;
        rd_dirty_all();
    }
}

void rd_origin(int *ox, int *oy)
{
    *ox = org_x;
    *oy = org_y;
}

void rd_set_world(ComposeFn world)
{
    world_fn = world;
}

void rd_set_zoom(int level)
{
    if (level < 0)
        level = 0;
    if (level >= ZOOM_LEVELS)
        level = ZOOM_LEVELS - 1;
    if (level == zoom)
        return;
    zoom = level;
    zin = ZOOM_IN[level];
    zout = ZOOM_OUT[level];
    rd_dirty_all();
}

int rd_zoom(void)
{
    return zoom;
}

int rd_zoom_pct(void)
{
    return 100 * zin / zout;
}

int rd_view_w(void)
{
    return VIEW_W * zout / zin;
}

int rd_view_h(void)
{
    return VIEW_H * zout / zin;
}

int rd_to_world(int screen_px)
{
    return screen_px * zout / zin;
}

void rd_set_tile(int size)
{
    if (size != TILE_SMALL && size != TILE_LARGE)
        size = TILE_SMALL;
    if (size == tile)
        return;
    tile = size;
    tiles_x = VIEW_W / tile;
    tiles_y = VIEW_H / tile;
    rd_dirty_all();
}

int rd_tile(void)
{
    return tile;
}

int rd_async(void)
{
    return async_on;
}

void rd_set_async(int on)
{
    if (!on)
        plat_blit_wait();
    async_on = on;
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

    int tx0 = x / tile;
    int tx1 = x1 / tile;
    int ty0 = y / tile;
    int ty1 = y1 / tile;
    int n = tx1 - tx0 + 1;
    uint32_t mask = (n >= 32 ? 0xFFFFFFFFu : ((1u << n) - 1u)) << tx0;

    for (int ty = ty0; ty <= ty1; ty++)
        dirty[ty] |= mask;
}

/* a world box: the screen may show it where it is, or a world's width to
 * either side (the world wraps) */
static int floor_div(int a, int b)
{
    return a >= 0 ? a / b : -((-a + b - 1) / b);
}

static void dirty_scaled(int wx, int wy, int w, int h)
{
    int sx0 = floor_div(wx * zin, zout), sy0 = floor_div(wy * zin, zout);
    int sx1 = floor_div((wx + w - 1) * zin, zout) + zin - 1;
    int sy1 = floor_div((wy + h - 1) * zin, zout) + zin - 1;

    rd_dirty_rect(sx0, sy0, sx1 - sx0 + 1, sy1 - sy0 + 1);
}

void rd_dirty_world(int x, int y, int w, int h)
{
    int wx = x - org_x;
    int wy = y - org_y;

    if (w <= 0 || h <= 0 || wy >= rd_view_h() || wy + h <= 0)
        return;
    dirty_scaled(wx, wy, w, h);
    dirty_scaled(wx - WORLD_W, wy, w, h);
    dirty_scaled(wx + WORLD_W, wy, w, h);
}

/* ===================================================================== */
/*  Composing a piece of the screen                                       */
/* ===================================================================== */
static uint16_t average4(uint16_t a, uint16_t b, uint16_t c, uint16_t d)
{
    int r = (a >> 11) + (b >> 11) + (c >> 11) + (d >> 11);
    int g = ((a >> 5) & 63) + ((b >> 5) & 63) + ((c >> 5) & 63) + ((d >> 5) & 63);
    int bl = (a & 31) + (b & 31) + (c & 31) + (d & 31);

    return (uint16_t)(((r >> 2) << 11) | ((g >> 2) << 5) | (bl >> 2));
}

/* the world under the screen piece dst (screen coordinates), into dst */
static void compose_world(Canvas *dst)
{
    Canvas w;

    if (!world_fn)
        return;
    if (zin == 1 && zout == 1) {
        w = *dst;
        w.x = org_x + dst->x;
        w.y = org_y + dst->y;
        world_fn(&w);
        return;
    }
    if (zin > 1) {                      /* small, then each pixel a block */
        w.px = scratch;
        w.x = org_x + dst->x / zin;
        w.y = org_y + dst->y / zin;
        w.w = (dst->w + zin - 1) / zin;
        w.h = (dst->h + zin - 1) / zin;
        world_fn(&w);
        for (int r = 0; r < dst->h; r++) {
            const uint16_t *src = scratch + (r / zin) * w.w;
            uint16_t *out = dst->px + r * dst->w;

            for (int i = 0; i < dst->w; i++)
                out[i] = src[i / zin];
        }
        return;
    }
    /* zoomed out: strips of world as wide as the scratch allows */
    int wh = dst->h * zout;
    int strip = (ZOOM_SCRATCH_PIXELS / wh) / zout * zout;

    if (strip < zout)
        strip = zout;
    for (int off = 0; off < dst->w * zout; off += strip) {
        w.px = scratch;
        w.x = org_x + dst->x * zout + off;
        w.y = org_y + dst->y * zout;
        w.w = dst->w * zout - off < strip ? dst->w * zout - off : strip;
        w.h = wh;
        world_fn(&w);
        for (int r = 0; r < dst->h; r++) {
            const uint16_t *a = scratch + (r * 2) * w.w;
            const uint16_t *b = a + w.w;
            uint16_t *out = dst->px + r * dst->w + off / zout;

            for (int i = 0; i < w.w / zout; i++)
                out[i] = average4(a[2 * i], a[2 * i + 1], b[2 * i], b[2 * i + 1]);
        }
    }
}

int rd_present(ComposeFn compose)
{
    int sent = 0;
    Canvas c;

    c.h = tile;

    for (int ty = 0; ty < tiles_y; ty++) {
        uint32_t m = dirty[ty];
        if (m == 0)
            continue;
        dirty[ty] = 0;

        int tx = 0;
        while (tx < tiles_x) {
            if (!((m >> tx) & 1u)) {
                tx++;
                continue;
            }
            int start = tx;
            while (tx < tiles_x && ((m >> tx) & 1u))
                tx++;

            c.px = run_buf[async_on ? next_buf : 0];
            c.x = start * tile;
            c.y = ty * tile;
            c.w = (tx - start) * tile;
            compose_world(&c);
            compose(&c);
            if (async_on) {
                plat_blit_async(c.px, start * tile, ty * tile, c.w, c.h);
                next_buf ^= 1;
            } else {
                plat_blit(c.px, start * tile, ty * tile, c.w, c.h);
            }
            sent += tx - start;
        }
    }
    return sent;
}

int rd_capture(ComposeFn compose, int (*emit)(const Canvas *c))
{
    Canvas c;

    plat_blit_wait();                   /* neither buffer may be in flight */
    c.px = run_buf[0];
    c.w = VIEW_W;
    c.h = TILE_SMALL;
    for (int ty = VIEW_H / TILE_SMALL - 1; ty >= 0; ty--) {
        c.x = 0;
        c.y = ty * TILE_SMALL;
        compose_world(&c);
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
    if ((unsigned)x < (unsigned)c->w && (unsigned)y < (unsigned)c->h)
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
    if (y < c->y) {
        h -= c->y - y;
        y = c->y;
    }
    if (y + h > c->y + c->h)
        h = c->y + c->h - y;
    for (int row = 0; row < h; row++)
        cv_hline(c, x, y + row, w, col);
}

void cv_frame(Canvas *c, int x, int y, int w, int h, uint16_t col)
{
    cv_hline(c, x, y, w, col);
    cv_hline(c, x, y + h - 1, w, col);
    cv_vline(c, x, y + 1, h - 2, col);
    cv_vline(c, x + w - 1, y + 1, h - 2, col);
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
        int y = cy + dy;

        if (y < c->y || y >= c->y + c->h)
            continue;
        int half = isqrt_small(rx * rx * (ry * ry - dy * dy) / (ry * ry));
        cv_hline(c, cx - half, y, 2 * half + 1, col);
    }
}

/* a one pixel line (Bresenham) */
void cv_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t col)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    if (!cv_overlaps(c, x0 < x1 ? x0 : x1, y0 < y1 ? y0 : y1,
                     x0 > x1 ? x0 : x1, y0 > y1 ? y0 : y1))
        return;
    for (;;) {
        cv_pixel(c, x0, y0, col);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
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
