/*
 * jellies.h - the jellyfish. They hover in the upper water, their bells
 * pulsing about every two seconds (some glow at night) (each pulse lifts the bell a little and it
 * sinks back), and drift sideways very slowly, now and then holding still.
 * How many, and how detailed, comes from the settings.
 *
 * Like the rest of the tank, a jellyfish that changes tells render.c which
 * tiles to redraw, and jellies_compose() draws whatever lies inside the canvas
 * it is given.
 *
 * Author: Thomas Dzubin
 */
#ifndef JELLIES_H
#define JELLIES_H

#include <stdint.h>

#include "render.h"

void jellies_reseed(uint32_t seed);
void jellies_apply_settings(void);              /* call after a setting changed */
void jellies_update(void);                      /* one tick                     */
void jellies_compose(Canvas *c, int shift, int glow_pass);

#endif /* JELLIES_H */
