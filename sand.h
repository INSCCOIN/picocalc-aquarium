/*
 * sand.h - the sea floor's changing face: tracks that crabs and blennies
 * leave in the sand and that fade away, and puffs of sand stirred up by a
 * turtle brushing the floor or by a storm. Tracks are drawn just after the
 * sand (under everything else); puffs after the fish.
 */
#ifndef SAND_H
#define SAND_H

#include <stdint.h>

#include "render.h"

enum { TRACK_FEET, TRACK_SCUFF };

void sand_reset(void);
void sand_track(int x, int kind);           /* a mark at the sand's top at x */
void sand_puff(int x, int y, int n, int power);   /* n grains, power 1..3   */
void sand_update(void);                     /* one tick                      */
void sand_compose_tracks(Canvas *c, int shift);
void sand_compose_puffs(Canvas *c, int shift);
void sand_set_colour(uint16_t col);         /* the colour of stirred sand    */

#endif /* SAND_H */
