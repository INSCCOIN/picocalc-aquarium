/*
 * dwellers.h - the bottom dwellers that are not fish: snails and shrimp. They
 * crawl on the sand, each at its own x with its feet on the sand's surface, so
 * they rise and fall with its ripples. A snail creeps along and rests. A
 * shrimp walks on little legs, rests, and now and then darts in a short hop.
 * How many of each and how detailed comes from the settings.
 *
 * Like the rest of the tank, a dweller that moves tells render.c which tiles to
 * redraw, and dwellers_compose() draws whatever lies inside the canvas it is
 * given. (The catfish are fish and live in fish.c.)
 *
 * Author: Thomas Dzubin
 */
#ifndef DWELLERS_H
#define DWELLERS_H

#include <stdint.h>

#include "render.h"

void dwellers_reseed(uint32_t seed);
void dwellers_apply_settings(void);             /* call after a setting changed */
void dwellers_update(void);                     /* one tick                     */
void dwellers_compose(Canvas *c, int shift);
void dwellers_startle(int x, int y, int radius);
void dwellers_life_second(void);                /* life mode: snail eggs        */

#endif /* DWELLERS_H */
