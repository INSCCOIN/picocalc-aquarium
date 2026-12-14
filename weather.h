/*
 * weather.h - rain and storms. Rain falls through the strip of sky and
 * dimples the surface; a storm brings rain, bigger and quicker waves, a
 * stronger current, dimmer light with flashes of lightning, and stirs the
 * sand. The WEATHER setting holds it CLEAR, RAIN or STORM, or lets it come
 * and go by itself (AUTO).
 */
#ifndef WEATHER_H
#define WEATHER_H

#include <stdint.h>

#include "render.h"

void weather_apply_settings(void);
void weather_update(uint32_t tick, int view_x, int view_y);
void weather_next(void);                /* on to the next WEATHER setting  */
const char *weather_name(void);         /* what the weather is now          */

int  weather_surface_dy(int wx);        /* the rain's dimples, + is down    */
int  weather_wave_gain(void);           /* the waves' height, 256 is calm   */
int  weather_wave_steps(void);          /* wave clock steps a wave step     */
int  weather_current_gain(void);        /* the current's strength, 256 calm */
int  weather_raining(void);
void weather_compose_sky(Canvas *c, int shift);   /* the falling rain      */

#endif /* WEATHER_H */
