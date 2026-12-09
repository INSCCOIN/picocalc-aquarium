/*
 * fish.h - the fish: tetras that school, angelfish and goldfish that wander
 * alone. They swim through the whole wide tank, turn round at its ends, and
 * are drawn from a few shapes (procedural, no stored pictures). How many of
 * each and how detailed comes from the settings.
 *
 * Like the rest of the tank, a fish that moves tells render.c which tiles to
 * redraw, and fish_compose() draws whatever lies inside the canvas it is given.
 *
 * Author: Thomas Dzubin
 */
#ifndef FISH_H
#define FISH_H

#include <stdint.h>

#include "render.h"

void fish_reseed(uint32_t seed);
void fish_apply_settings(int view_x);       /* call after any setting changed */
void fish_update(int view_x, uint32_t tick);/* one tick of swimming           */
void fish_compose(Canvas *c, int view_x);

#endif /* FISH_H */
