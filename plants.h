/*
 * plants.h - the plants: grass, fern, tall stem and moss, rooted in the sand
 * at fixed places. The fronds lean with the water current at their own height,
 * so a plant ripples as the current changes; moss stays put. How many of each
 * and how detailed (which also sets how often a plant is redrawn) comes from
 * the settings.
 *
 * Like the rest of the tank, a plant that moves tells render.c which tiles to
 * redraw, and plants_compose() draws whatever lies inside the canvas it is
 * given. There are two layers: plants behind the fish and plants in front.
 *
 * Author: Thomas Dzubin
 */
#ifndef PLANTS_H
#define PLANTS_H

#include <stdint.h>

#include "render.h"

void plants_apply_settings(int view_x);         /* call after a setting changed */
void plants_update(int view_x, uint32_t tick);  /* one tick                     */
void plants_compose(Canvas *c, int view_x, int layer);

#endif /* PLANTS_H */
