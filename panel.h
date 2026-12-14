/*
 * panel.h - the settings panel drawn over the sea, in pages: F1 opens the
 * sea life (a row for each kind of animal with its count and detail level),
 * F2 the sounds (an on or off for each), F3 the sea floor (plants, coral,
 * rocks, the wreck, the vents) and F4 the world (current, day length, life
 * mode, marine snow, waves, art style, tile size, second core, status box,
 * battery). Up and Down
 * pick the row, Left and Right change the chosen field, Tab switches between
 * the count and the detail. Every change is live at once. The key that opened
 * a page, pressed again, closes the panel and keeps the changes for the
 * running program only; Enter closes it and saves them to the SD card (the
 * program does the saving); Esc closes it and drops them (the program puts
 * the old values back). F1 to F4 swap between the pages. On the sound page
 * Space asks the program to play the chosen sound (PANEL_TEST), so a sound
 * that rarely comes by itself can be judged.
 *
 * Author: Thomas Dzubin
 */
#ifndef PANEL_H
#define PANEL_H

#include "render.h"

#define PANEL_NONE     0        /* nothing the program must do            */
#define PANEL_CHANGED  1        /* a value changed: apply the settings    */
#define PANEL_SAVE     2        /* closed with Enter: keep and save       */
#define PANEL_CANCEL   3        /* closed with Esc: put the old ones back */
#define PANEL_LIVE     4        /* closed with its F key: keep, do not save */
#define PANEL_TEST     5        /* Space on the sound page: play the row   */

int  panel_page_for_key(int code);  /* the page a key opens, or -1         */
void panel_open(int page);          /* PAGE_...                            */
int  panel_is_open(void);
int  panel_row(void);               /* the chosen row of SETTING_ROWS      */
int  panel_key(int code);       /* a key press; returns a PANEL_ value    */
void panel_compose(Canvas *c);  /* draws the panel if it is open          */

#endif /* PANEL_H */
