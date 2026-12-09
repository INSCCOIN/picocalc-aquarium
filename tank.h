/*
 * tank.h - the aquarium itself: the wide world, the view into it, the water
 * current, the air stones and their bubbles. It tells render.c which tiles to
 * redraw (rd_dirty_rect) and draws what is in a canvas (tank_compose). What
 * the tank holds and how detailed it is comes from the settings.
 *
 * Author: Thomas Dzubin
 */
#ifndef TANK_H
#define TANK_H

#include <stdint.h>

#include "render.h"

void tank_init(uint32_t seed);          /* also applies the settings         */
void tank_reseed(uint32_t seed);
void tank_apply_settings(void);         /* call after any setting changed    */
void tank_update(int pan_dir);          /* one tick; pan_dir is -1, 0 or 1   */
void tank_compose(Canvas *c);           /* background, decor, then animals   */

int  tank_bubble_count(void);           /* bubbles in the water now          */

/* for the plants: the sideways push of the water at a world point (1/256
 * pixel per tick, with the user's strength applied) and the height of the
 * sand's surface at a world x */
int  tank_current_at(int wx, int wy);
int  tank_sand_top(int wx);

#endif /* TANK_H */
