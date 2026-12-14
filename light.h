/*
 * light.h - the light of the ocean: deeper water is darker and bluer, and
 * the day turns to dusk, night and dawn (as fast as the DAY LENGTH setting
 * says; HOLD keeps the time where it is). After the scene is drawn,
 * light_tint() darkens every pixel by the light of its depth and the time;
 * what glows is drawn after that.
 */
#ifndef LIGHT_H
#define LIGHT_H

#include <stdint.h>

#include "render.h"

void     light_apply_settings(void);
int      light_update(uint32_t tick);   /* 1: the light changed; redraw all */
int      light_level(void);             /* 0 (night) .. 256 (day)           */
int      light_is_night(void);
uint16_t light_sky_col(void);
void     light_tint(Canvas *c);
void     light_next(void);              /* on to dusk, night, dawn or day   */
const char *light_phase_name(void);
int      light_moon_phase(void);        /* 0 new .. MOON_PHASES / 2 full    */
void     light_theme_changed(void);     /* the sky's colour changed         */
uint32_t light_days(void);              /* days gone by                     */
void     light_set_season(int r, int g, int b);   /* the water's tint, 256 */
void     light_set_weather(int dim, int flash);   /* clouds, lightning     */

#endif /* LIGHT_H */
