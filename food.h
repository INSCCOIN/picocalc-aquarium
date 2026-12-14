/*
 * food.h - flakes of food: F drops a pinch over the view. They sink and
 * drift with the current; fish chase and eat them; what reaches the sand
 * lies there a while for the crabs, snails and shrimp.
 */
#ifndef FOOD_H
#define FOOD_H

#include "render.h"

void food_drop(int x, int y);
void food_update(void);
void food_compose(Canvas *c, int shift, int settled_pass);

/* the nearest flake within radius of (x, y): sinking ones (settled 0) or
 * ones on the sand (settled 1), or either (settled -1). Returns its number, or -1. */
int  food_nearest(int x, int y, int radius, int settled, int *fx, int *fy);
void food_eat(int i);
int  food_count(void);                  /* flakes in the water or on the sand */

#endif /* FOOD_H */
