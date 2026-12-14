/*
 * fish.h - the fish: two schools (sardines and chromis) that swim round a
 * leader nobody sees, and reef fish that each go their own way. They swim
 * through the whole wide ocean (it wraps round), chase food, flee from a tap
 * and from the sharks, rest low at night, and in life mode grow up, get
 * hungry, have young and grow old. They are drawn from a few shapes, as
 * sprites baked from them, or as hand-made pixel art.
 *
 * Like the rest of the sea, a fish that moves tells render.c which tiles to
 * redraw, and fish_compose() draws whatever lies inside the canvas it is given.
 *
 * Author: Thomas Dzubin (the aquarium's fish); the ocean rework builds on it.
 */
#ifndef FISH_H
#define FISH_H

#include <stdint.h>

#include "render.h"

void fish_reseed(uint32_t seed);
void fish_apply_settings(void);             /* call after any setting changed */
void fish_update(uint32_t tick);            /* one tick of swimming           */
void fish_compose(Canvas *c, int shift);
void fish_compose_glow(Canvas *c, int shift);  /* after the light tint */

void fish_food_dropped(void);
void fish_startle(int x, int y, int radius);

/* for following: where fish idx is (0 if it is not in the sea) and its name */
int  fish_pos(int idx, int *x, int *y);
const char *fish_name(int idx);

/* life mode: once a second; and the state kept on the card */
void fish_life_second(int happiness);
int  fish_life_pack(uint8_t *buf, int max);     /* bytes written           */
void fish_life_unpack(const uint8_t *buf, int len);
int  fish_count_live(void);
int  fish_hunger_average(void);                 /* 0..255                  */

#endif /* FISH_H */
