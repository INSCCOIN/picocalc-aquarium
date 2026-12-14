/*
 * art.h - hand-made pixel art for some of the animals (the PIXEL art style).
 * A picture is a block of characters, one per pixel, each a key into the
 * picture's own colours ('.' is nothing). The built-in pictures are in
 * art_const.h. Pictures in OCEANART.TXT on the SD card (loaded with L) take
 * the place of the built-in ones of the same name, so anyone can draw their
 * own; see the README for the file's form.
 */
#ifndef ART_H
#define ART_H

#include <stdint.h>

#include "render.h"

typedef struct {
    const char     *name;
    uint8_t         w, h;
    const char     *data;           /* w * h keys, row after row           */
    const char     *keys;           /* the keys of the colours             */
    const uint16_t *cols;           /* their colours                       */
    uint8_t         ncols;
} ArtPic;

enum { ART_CLOWN, ART_BTANG, ART_YTANG, ART_BUTTERFLY, ART_PUFFER,
       ART_PUFFER_BIG, ART_SEAHORSE, ART_CRAB, ART_TURTLE_A, ART_TURTLE_B,
       ART_GRAMMA, ART_MANDARIN, ART_HAWK, ART_WRASSE, ART_COUNT };

const ArtPic *art_get(int id);          /* the user's, the built-in, or NULL */
int  art_for_fish(int species, int puff_stage);     /* an ART_ id, or -1   */
int  art_load_user(void);               /* pictures read from the card      */
uint32_t art_generation(void);          /* changes when pictures change     */

/* draw a picture with its middle at (cx, cy), facing right (f = 1) or
 * mirrored (f = -1), at pct percent of its size */
void art_draw(Canvas *c, const ArtPic *a, int cx, int cy, int f, int pct);

#endif /* ART_H */
