/*
 * sprite.c - baked pictures, see sprite.h. Portable C.
 *
 * Format of a sprite in a store, from its offset: the number of columns, the
 * column of the first one relative to the centre (a signed byte), then for each
 * column the number of runs and each run as: first row relative to the centre
 * (signed), length, colour high byte, colour low byte. Offset 0 is never a
 * sprite (the store starts using its bytes at 1).
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "aquarium_const.h"
#include "render.h"
#include "sprite.h"

static uint16_t scratch[SPRITE_SCRATCH_W * SPRITE_SCRATCH_H];

void sprite_store_clear(SpriteStore *st)
{
    st->used = 1;
}

uint16_t sprite_bake(SpriteStore *st, int left, int right, int up, int down,
                     SpriteDrawFn fn, const void *arg)
{
    int w = left + right + 1, h = up + down + 1;
    uint16_t start = st->used;
    uint16_t at;
    Canvas cv;

    if (st->used == 0)
        st->used = start = 1;
    if (w > SPRITE_SCRATCH_W || h > SPRITE_SCRATCH_H || w > 255)
        return SPRITE_FAILED;

    for (int i = 0; i < w * h; i++)
        scratch[i] = SPRITE_KEY;
    cv.px = scratch;
    cv.x = 0;
    cv.y = 0;
    cv.w = w;
    cv.h = h;
    fn(&cv, left, up, arg);

    at = start;
    if (at + 2 > st->size)
        return SPRITE_FAILED;
    st->buf[at++] = (uint8_t)w;
    st->buf[at++] = (uint8_t)(int8_t)-left;
    for (int x = 0; x < w; x++) {
        uint16_t count_at = at;
        int runs = 0;

        if (at + 1 > st->size)
            return SPRITE_FAILED;
        st->buf[at++] = 0;
        for (int y = 0; y < h;) {
            uint16_t col = scratch[y * w + x];
            int y1 = y;

            if (col == SPRITE_KEY) {
                y++;
                continue;
            }
            while (y1 + 1 < h && scratch[(y1 + 1) * w + x] == col)
                y1++;
            if (at + 4 > st->size)
                return SPRITE_FAILED;
            st->buf[at++] = (uint8_t)(int8_t)(y - up);
            st->buf[at++] = (uint8_t)(y1 - y + 1);
            st->buf[at++] = (uint8_t)(col >> 8);
            st->buf[at++] = (uint8_t)(col & 255);
            runs++;
            y = y1 + 1;
        }
        st->buf[count_at] = (uint8_t)runs;
    }
    st->used = at;
    return start;
}

void sprite_draw(Canvas *c, const SpriteStore *st, uint16_t off, int cx,
                 int cy, int f, int squash)
{
    const uint8_t *p = &st->buf[off];
    int cols = *p++;
    int u = (int8_t)*p++;

    for (int j = 0; j < cols; j++, u++) {
        int runs = *p++;
        int x = cx + f * (u * squash / 256);

        for (int k = 0; k < runs; k++, p += 4)
            cv_vline(c, x, cy + (int8_t)p[0], p[1],
                     (uint16_t)((p[2] << 8) | p[3]));
    }
}
