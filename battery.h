/*
 * battery.h - the battery indicator at the top right of the screen: a small
 * battery filled to the charge level, a "+" while charging, and the
 * percentage. The level is read from the keyboard controller every few
 * seconds (plat_battery()); the indicator can be switched off on the tank page
 * of the settings, and then nothing is read.
 *
 * Author: Thomas Dzubin
 */
#ifndef BATTERY_H
#define BATTERY_H

#include <stdint.h>

#include "render.h"

/* call often with the clock: reads when due and marks its box for redrawing
 * when it looks different (or was switched on or off) */
void battery_service(uint32_t now_ms);
int  battery_on_battery(void);          /* 1: read, and not charging        */
void battery_compose(Canvas *c);

#endif /* BATTERY_H */
