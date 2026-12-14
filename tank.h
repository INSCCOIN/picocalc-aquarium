/*
 * tank.h - the ocean itself: the wide world and the view into it, the water,
 * the surface and its waves, the sea floor, the water current, the vents and
 * their bubbles. It runs everything that lives in the sea, tells render.c
 * which tiles to redraw and draws whatever lies in the canvas it is handed
 * (tank_compose), in layers, then the light of the depth and of the time of
 * day over it, then whatever glows.
 *
 * Author: Thomas Dzubin (the aquarium); the ocean rework builds on it.
 */
#ifndef TANK_H
#define TANK_H

#include <stdint.h>

#include "render.h"

void tank_init(uint32_t seed);          /* also applies the settings         */
void tank_reseed(uint32_t seed);
void tank_apply_settings(void);         /* call after any setting changed    */
void tank_layout_changed(void);         /* call after the layout changed     */
void tank_update(int pan_x, int pan_y); /* one tick; pan is -1, 0 or 1 each  */
void tank_compose(Canvas *c);           /* everything in the sea             */

int  tank_bubble_count(void);           /* bubbles in the water now          */

/* the view: the world point at the screen's top left */
void tank_view(int *x, int *y);
void tank_set_view(int x, int y);       /* kept in the world                 */
void tank_set_zoom(int level);          /* rd_set_zoom, about the view's middle */

/* following a fish (or a turtle): the next one along, or none */
int  tank_follow_next(void);            /* 0: there is nothing to follow     */
void tank_follow_stop(void);
int  tank_following(void);
const char *tank_follow_name(void);

void tank_feed(void);                   /* a pinch of food over the view     */
void tank_tap(void);                    /* a tap: things in view startle     */

/* for the others: the sideways push of the water at a world point (1/256
 * pixel per tick, with the user's strength applied), the height of the sand
 * at a world x, and of the surface; and a ripple on the surface */
int  tank_current_at(int wx, int wy);
int  tank_sand_top(int wx);
int  tank_surface_y(int wx);
void tank_ripple(int wx);
uint32_t tank_ticks(void);

#endif /* TANK_H */
