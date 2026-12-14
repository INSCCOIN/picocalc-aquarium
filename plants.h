/*
 * plants.h - the swaying plants of the sea floor: kelp, seagrass, sea fans
 * and anemones. They stand where the layout says. Each frond leans with the
 * water current at its own height, so a plant ripples as the current
 * changes. How detailed they are (which also sets how often a plant is
 * posed again) comes from the settings.
 *
 * There are two layers: plants behind the fish and plants in front.
 *
 * Author: Thomas Dzubin (the aquarium's plants); the ocean rework builds on it.
 */
#ifndef PLANTS_H
#define PLANTS_H

#include <stdint.h>

#include "render.h"

void plants_apply_settings(void);               /* call after a setting changed */
void plants_rebuild(void);                      /* after the layout changed     */
void plants_update(uint32_t tick);              /* one tick                     */
void plants_compose(Canvas *c, int shift, int layer);

/* for the seahorses: a kelp or seagrass to hold, picked with r (a layout
 * item number, or -1), and the point a share of the way up its first frond
 * (frac 0..256); 0 if that item is not a stem in the sea now */
int  plants_pick_stem(uint32_t r);
int  plants_stem_at(int item, int frac, int *x, int *y);

/* for the clownfish: the middle of the crown of the n-th anemone (counted
 * round if n is past the last); 0 if there are none */
int  plants_anemone(int n, int *x, int *y);

#endif /* PLANTS_H */
