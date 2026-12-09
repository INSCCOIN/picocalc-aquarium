/*
 * snapshot.h - save the screen as a 24-bit BMP picture. The screen is not read
 * back from the LCD: it is composed again, a row of tiles at a time, straight
 * into the file, so the picture is exactly what the program shows (panels and
 * status box included) and no big buffer is needed.
 *
 * Author: Thomas Dzubin
 */
#ifndef SNAPSHOT_H
#define SNAPSHOT_H

#include "render.h"

/* Save the screen as the next free AQUAnnnn.BMP. compose is the function that
 * draws a canvas (the same one the screen uses). On success returns 1 and puts
 * the file name in name (SNAP_NAME_LEN bytes); returns 0 if it could not. */
int snapshot_save(ComposeFn compose, char *name);

#endif /* SNAPSHOT_H */
