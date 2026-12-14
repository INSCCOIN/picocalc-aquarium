/*
 * layout.h - what stands where on the sea floor: a list of items (kelp,
 * coral, rocks, a wreck, vents ...), each with a kind, a place, a variant and
 * a layer. The first n items of each kind are shown, n being that kind's
 * count in the settings. Edit mode adds and takes away items; the list can
 * be saved to and loaded from the SD card.
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include <stdint.h>

#include "aquarium_const.h"

void layout_defaults(void);
int  layout_count(void);
const LayoutDef *layout_item(int i);
int  layout_shown(int i);           /* 1 if item i is in the sea now       */
int  layout_kind_total(int kind);   /* items of a kind in the list         */
uint32_t layout_generation(void);   /* changes whenever the list changes   */
void layout_refresh(void);          /* after the counts changed            */

/* edit: returns 1 if it worked (0: no room, or nothing there) */
int  layout_add(int kind, int x);
int  layout_nearest(int x, int radius);     /* a shown item, or -1          */
int  layout_remove(int i);

int  layout_save(void);
int  layout_load(void);             /* 1 if a saved layout was read        */

#endif /* LAYOUT_H */
