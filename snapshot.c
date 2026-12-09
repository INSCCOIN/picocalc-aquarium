/*
 * snapshot.c - the screen snapshot (see snapshot.h). Portable C: the file is
 * written through plat_file_*() and the screen is composed by render.c.
 *
 * The picture is a bottom-up 24-bit BMP (BGR, no padding because a row of 320
 * pixels is 960 bytes), so the screen is composed from the bottom row of tiles
 * up and the pixel rows of each are written last first.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>
#include <stdio.h>

#include "platform.h"
#include "aquarium_const.h"
#include "render.h"
#include "snapshot.h"

#define ROW_BYTES    (VIEW_W * 3)
#define IMAGE_BYTES  (ROW_BYTES * VIEW_H)

static uint8_t out_buf[SNAP_ROWS_PER_WRITE * ROW_BYTES];
static int     out_rows;                /* picture rows waiting in out_buf */
static int     next_number = 1;         /* the name number to try next     */

static void put16(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, v);
    put16(p + 2, v >> 16);
}

static int write_header(void)
{
    uint8_t h[BMP_HEADER_BYTES] = { 0 };

    h[0] = 'B';
    h[1] = 'M';
    put32(h + 2, BMP_HEADER_BYTES + IMAGE_BYTES);   /* file size             */
    put32(h + 10, BMP_HEADER_BYTES);                /* where the pixels start */
    put32(h + 14, 40);                              /* picture header size   */
    put32(h + 18, VIEW_W);
    put32(h + 22, VIEW_H);                          /* positive: bottom up   */
    put16(h + 26, 1);                               /* planes                */
    put16(h + 28, 24);                              /* bits a pixel          */
    put32(h + 34, IMAGE_BYTES);
    put32(h + 38, BMP_PIXELS_PER_METRE);
    put32(h + 42, BMP_PIXELS_PER_METRE);
    return plat_file_append(h, BMP_HEADER_BYTES);
}

static int flush_rows(void)
{
    int ok = 1;

    if (out_rows > 0)
        ok = plat_file_append(out_buf, out_rows * ROW_BYTES);
    out_rows = 0;
    return ok;
}

/* one row of tiles: its pixel rows go to the file last first */
static int emit_tiles(const Canvas *c)
{
    for (int r = c->h - 1; r >= 0; r--) {
        const uint16_t *src = c->px + r * c->w;
        uint8_t *d = out_buf + out_rows * ROW_BYTES;

        for (int x = 0; x < c->w; x++) {
            uint16_t p = src[x];
            uint8_t r5 = (uint8_t)((p >> 11) & 31);
            uint8_t g6 = (uint8_t)((p >> 5) & 63);
            uint8_t b5 = (uint8_t)(p & 31);

            *d++ = (uint8_t)((b5 << 3) | (b5 >> 2));
            *d++ = (uint8_t)((g6 << 2) | (g6 >> 4));
            *d++ = (uint8_t)((r5 << 3) | (r5 >> 2));
        }
        if (++out_rows == SNAP_ROWS_PER_WRITE && !flush_rows())
            return 0;
    }
    return 1;
}

int snapshot_save(ComposeFn compose, char *name)
{
    int created = 0;
    uint8_t probe;

    /* skip the names already on the card (found once, then remembered) */
    while (next_number <= SNAP_NUMBER_MAX) {
        snprintf(name, SNAP_NAME_LEN, SNAP_NAME_FORMAT, next_number);
        if (plat_store_read(name, &probe, 1) < 0)
            break;
        next_number++;
    }

    for (int t = 0; t < SNAP_NAME_TRIES && next_number <= SNAP_NUMBER_MAX; t++) {
        snprintf(name, SNAP_NAME_LEN, SNAP_NAME_FORMAT, next_number++);
        if (plat_file_create(name)) {       /* fails if the name is taken */
            created = 1;
            break;
        }
    }
    if (!created)
        return 0;

    out_rows = 0;
    int ok = write_header() && rd_capture(compose, emit_tiles) && flush_rows();
    if (!plat_file_close())
        ok = 0;
    return ok;
}
