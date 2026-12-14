/*
 * seasons.h - the turning year and coral spawning night. With SEASONS on
 * AUTO the year moves on a season every SEASON_DAYS days (or the setting
 * holds one): spring greens the water and fills it with plankton, summer
 * is clear and brings the manta rays, autumn is amber, winter is cold and
 * blue and brings the whales by. On coral spawning night (the full moon,
 * or every night, as the CORAL SPAWNING setting says) the corals let go
 * clouds of glowing specks that rise towards the surface.
 */
#ifndef SEASONS_H
#define SEASONS_H

#include <stdint.h>

#include "render.h"

enum { SEA_SPRING, SEA_SUMMER, SEA_AUTUMN, SEA_WINTER, SEA_NONE };

void seasons_apply_settings(void);
void seasons_update(uint32_t tick, int view_x, int view_y);
void seasons_next(void);                /* on to the next SEASONS setting  */
int  seasons_now(void);                 /* SEA_..., SEA_NONE when off      */
const char *seasons_name(void);         /* what the season is now          */
int  seasons_snow_pct(void);            /* plankton and marine snow, 100   */
int  seasons_spawning(void);            /* 1: the corals spawn tonight     */
void seasons_compose(Canvas *c, int shift);     /* the specks, after tint */

#endif /* SEASONS_H */
