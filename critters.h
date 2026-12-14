/*
 * critters.h - the animals with ways of their own: seahorses that hold on to
 * kelp and seagrass, moray eels that live in the shipwreck, sea turtles that
 * cruise and go up to breathe, hermit crabs on the sand, and blennies that
 * hop from rock to rock. How many of each comes from the settings.
 *
 * Like the rest of the sea, a critter that moves tells render.c which tiles
 * to redraw, and critters_compose() draws whatever lies inside the canvas.
 */
#ifndef CRITTERS_H
#define CRITTERS_H

#include <stdint.h>

#include "render.h"

void critters_reseed(uint32_t seed);
void critters_apply_settings(void);
void critters_layout_changed(void);         /* the plants and rocks moved   */
void critters_update(uint32_t tick);
void critters_compose(Canvas *c, int shift, int layer);
void critters_startle(int x, int y, int radius);
int  critters_turtle_pos(int i, int *x, int *y);   /* 0 if not in the sea  */

#endif /* CRITTERS_H */
