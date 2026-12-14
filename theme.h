/*
 * theme.h - the ocean's colours as a theme: the water from the surface to
 * the deep, the sand, the rock under it and the sky by day. A few themes are
 * built in (OCEAN, TROPICAL, KELP FOREST, ARCTIC, TWILIGHT); more can be
 * written in OCEANTHM.TXT on the SD card, in the same plain style as
 * OCEANART.TXT, and a theme there may also set any setting by its name
 * (KELP=14). The THEME setting picks one; T on the ocean picks the next,
 * and K writes all of them to OCEANTHM.TXT, to copy and change.
 */
#ifndef THEME_H
#define THEME_H

#include <stdint.h>

int  theme_count(void);                 /* built in and loaded             */
const char *theme_name(int i);          /* "-" if there is no such theme   */
int  theme_apply(void);                 /* the THEME setting; 1: changed   */
int  theme_load_user(void);             /* OCEANTHM.TXT: themes read       */
int  theme_save(void);                  /* write them all; 1: done         */

/* the colours now */
void     theme_water(int which, int *r, int *g, int *b);   /* 0 top, 1 bottom, 2 deep */
uint16_t theme_sand(int i);             /* i 0..SAND_COL_COUNT-1           */
uint16_t theme_rock(int i);             /* i 0..3                          */
uint16_t theme_sky(void);
uint32_t theme_generation(void);

#endif /* THEME_H */
