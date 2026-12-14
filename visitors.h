/*
 * visitors.h - the rarer life of the open ocean and the deep: manta rays
 * glide by in summer, the shadow of a whale passes far off in winter, a
 * giant squid now and then patrols the trench, glowing siphonophores drift
 * in the dark zone, black smokers with tube worms stand at the deep vents,
 * and the skeleton of a whale lies on the trench floor. The VISITORS
 * setting turns them all off; SIPHONOPHORES sets how many drift.
 */
#ifndef VISITORS_H
#define VISITORS_H

#include <stdint.h>

#include "render.h"

enum { VIS_DISTANT, VIS_MIDDLE, VIS_GLOW };     /* drawing passes          */

void visitors_reseed(uint32_t seed);
void visitors_apply_settings(void);
void visitors_update(uint32_t tick, int view_x, int view_y);
void visitors_compose(Canvas *c, int shift, int pass);
const char *visitors_call(void);        /* bring one by now: its name, or
                                         * NULL if they are off           */

#endif /* VISITORS_H */
