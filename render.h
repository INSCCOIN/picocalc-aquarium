/*
 * render.h - the dirty-tile screen and the drawing primitives.
 *
 * The screen is a grid of tiles (16 or 32 pixels square, a setting).
 * Whatever moves marks the tiles under it dirty; rd_present() then composes
 * each run of side-by-side dirty tiles in one row into an off-screen Canvas
 * (by calling the compose function once per run) and sends it to the LCD.
 * Nothing else is ever redrawn. With the second core on, one run is sent
 * while the next is composed.
 *
 * A canvas is placed in WORLD coordinates: the screen's top left is the
 * world point (ox, oy) set with rd_set_origin(), so the world can be drawn
 * as it is and the screen is only a window on it. The world wraps round
 * sideways, so a canvas near the seam can reach past WORLD_W (its x runs on
 * from ox, it is not wrapped); whatever is drawn near x 0 must then be drawn
 * WORLD_W further on as well (tank.c does that). The world is drawn by the
 * function given to rd_set_world(), at the zoom (a canvas may then be in a
 * scratch buffer, scaled onto the screen after). Boxes, text and panels on
 * the screen itself are drawn by the function given to rd_present(), on a
 * canvas at the screen's own coordinates.
 *
 * Every drawing call clips to the canvas, so a caller never needs to know
 * which run it is drawing into.
 *
 * Author: Thomas Dzubin
 */
#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>

typedef struct {
    uint16_t *px;       /* pixels, row after row, w per row              */
    int x, y;           /* position of the top left pixel                */
    int w, h;
} Canvas;

typedef void (*ComposeFn)(Canvas *c);

/* Dirty tiles */
void rd_init(void);
void rd_set_origin(int ox, int oy);     /* the world point at the screen's top
                                         * left; a change redraws it all   */
void rd_set_world(ComposeFn world);     /* draws the world into a canvas in
                                         * world coordinates               */

/* Zoom: ZOOM_LEVELS levels (50%, 100%, 200%, 400%); the world is drawn
 * larger or smaller, what compose() draws over it is not. The view then
 * shows rd_view_w() x rd_view_h() world pixels. */
void rd_set_zoom(int level);
int  rd_zoom(void);
int  rd_zoom_pct(void);
int  rd_view_w(void);
int  rd_view_h(void);
int  rd_to_world(int screen_px);        /* a screen distance in world pixels */
void rd_origin(int *ox, int *oy);
void rd_set_tile(int size);             /* TILE_SMALL or TILE_LARGE        */
int  rd_tile(void);
void rd_set_async(int on);              /* send on the second core          */
int  rd_async(void);
void rd_dirty_world(int x, int y, int w, int h);  /* world pixels          */
void rd_dirty_rect(int x, int y, int w, int h);   /* screen pixels, clipped */
void rd_dirty_all(void);
/* Each dirty run of tiles: the world (rd_set_world) is drawn into it, then
 * compose() draws over it in screen coordinates (boxes, text, panels). */
int  rd_present(ComposeFn compose);               /* returns tiles sent     */

/* Compose the whole screen a row of small tiles at a time, the bottom row
 * first, and hand each full-width canvas to emit(). Nothing is sent to the
 * LCD and the dirty tiles are left as they were. Returns 0 if emit()
 * returns 0. The canvas handed over is at screen coordinates. */
int  rd_capture(ComposeFn compose, int (*emit)(const Canvas *c));

/* Primitives, all clipped to the canvas */
int  cv_overlaps(const Canvas *c, int x0, int y0, int x1, int y1); /* inclusive */
void cv_pixel(Canvas *c, int x, int y, uint16_t col);
void cv_hline(Canvas *c, int x, int y, int len, uint16_t col);
void cv_vline(Canvas *c, int x, int y, int len, uint16_t col);
void cv_rect(Canvas *c, int x, int y, int w, int h, uint16_t col);
void cv_frame(Canvas *c, int x, int y, int w, int h, uint16_t col);
void cv_ellipse(Canvas *c, int cx, int cy, int rx, int ry, uint16_t col);
void cv_line(Canvas *c, int x0, int y0, int x1, int y1, uint16_t col);
void cv_text(Canvas *c, int x, int y, const char *s, uint16_t col);

#endif /* RENDER_H */
