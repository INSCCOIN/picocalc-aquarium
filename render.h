/*
 * render.h - the dirty-tile screen and the drawing primitives.
 *
 * The screen is a grid of TILE_SIZE tiles. Whatever moves marks the tiles
 * under it dirty; rd_present() then composes each run of side-by-side dirty
 * tiles in one row into an off-screen Canvas (by calling the compose function
 * once per run) and sends it to the LCD. Nothing else is ever redrawn.
 *
 * Every drawing call takes screen coordinates and clips to the canvas, so a
 * caller never needs to know which run it is drawing into.
 *
 * Author: Thomas Dzubin
 */
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>

typedef struct {
    uint16_t *px;       /* pixels, row after row, w per row              */
    int x, y;           /* screen position of the top left pixel         */
    int w, h;
} Canvas;

typedef void (*ComposeFn)(Canvas *c);

/* Dirty tiles */
void rd_init(void);
void rd_dirty_rect(int x, int y, int w, int h);   /* screen pixels, clipped */
void rd_dirty_all(void);
int  rd_present(ComposeFn compose);               /* returns tiles sent     */

/* Compose the whole screen a row of tiles at a time, the bottom row first,
 * and hand each full-width canvas to emit(). Nothing is sent to the LCD and
 * the dirty tiles are left as they were. Returns 0 if emit() returns 0. */
int  rd_capture(ComposeFn compose, int (*emit)(const Canvas *c));

/* Primitives, all clipped to the canvas */
int  cv_overlaps(const Canvas *c, int x0, int y0, int x1, int y1); /* inclusive */
void cv_pixel(Canvas *c, int x, int y, uint16_t col);
void cv_hline(Canvas *c, int x, int y, int len, uint16_t col);
void cv_vline(Canvas *c, int x, int y, int len, uint16_t col);
void cv_rect(Canvas *c, int x, int y, int w, int h, uint16_t col);
void cv_frame(Canvas *c, int x, int y, int w, int h, uint16_t col);
void cv_ellipse(Canvas *c, int cx, int cy, int rx, int ry, uint16_t col);
void cv_text(Canvas *c, int x, int y, const char *s, uint16_t col);

#endif /* RENDER_H */
