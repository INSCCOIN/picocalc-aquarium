/*
 * sprite.h - small pictures that are drawn many times. A sprite is made once
 * ("baked") by letting the normal drawing code draw an animal into a scratch
 * bitmap, which is then kept as a list of vertical runs of colour for each
 * column. Drawing a sprite is then one vertical line per run, with the same
 * mirroring and thinning (for a turning fish) as the shape drawing, so the
 * two styles look alike. The pictures live in a store with a fixed size; when
 * a store is full the caller draws the shapes instead.
 *
 * A sprite is placed by its centre: the column and row the baking code was
 * told to draw at. Later, other sources of pictures (hand-made bitmaps) can
 * be stored in the same form.
 *
 * Author: Thomas Dzubin
 */
#ifndef SPRITE_H
#define SPRITE_H

#include <stdint.h>

#include "render.h"

#define SPRITE_NOT_BAKED   0        /* offset of a sprite that is not made yet */
#define SPRITE_FAILED      0xFFFF   /* offset of one that did not fit          */

typedef struct {
    uint8_t  *buf;
    uint16_t  size, used;
} SpriteStore;

/* draws the thing at (cx, cy) of the canvas it is given */
typedef void (*SpriteDrawFn)(Canvas *c, int cx, int cy, const void *arg);

void     sprite_store_clear(SpriteStore *st);   /* forget every sprite in it */

/* Bake: draw with fn into the scratch bitmap with the centre at the middle of
 * a box that reaches left, right, up and down by the given pixels, and keep
 * the result. Returns the sprite's offset, or SPRITE_FAILED. */
uint16_t sprite_bake(SpriteStore *st, int left, int right, int up, int down,
                     SpriteDrawFn fn, const void *arg);

/* Draw a baked sprite with its centre at (cx, cy). f is +1, or -1 to mirror,
 * and squash (256 is full width) thins it towards its centre column. */
void     sprite_draw(Canvas *c, const SpriteStore *st, uint16_t off, int cx,
                     int cy, int f, int squash);

#endif /* SPRITE_H */
