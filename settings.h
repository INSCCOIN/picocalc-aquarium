/*
 * settings.h - what the user can change: a count and a detail level for each
 * kind of thing in the tank (the rows in SETTING_ROWS), kept in the SD card's
 * OCEAN.CFG file between runs.
 *
 * Author: Thomas Dzubin
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#define FIELD_COUNT   0
#define FIELD_DETAIL  1

void settings_defaults(void);
int  settings_count(int row);
int  settings_detail(int row);
void settings_set_count(int row, int v);    /* kept in range; for life and edit */
int  settings_has_field(int row, int field);    /* 1 if the row has it     */

/* Change a field by one step up (dir +1) or down (dir -1), keeping it in its
 * range. Returns 1 if the value changed. */
int  settings_adjust(int row, int field, int dir);

/* The panel works on the settings live, so it remembers them when it opens
 * (settings_remember) and puts them back if the user cancels
 * (settings_revert, which returns 1 if anything had changed). */
void settings_remember(void);
int  settings_revert(void);

void settings_load(void);   /* from the SD card; keeps the defaults if none */
int  settings_load_ok(void); /* the same; 1 if a saved file was read      */
int  settings_save(void);   /* returns 1 if saved and read back correctly   */

#endif /* SETTINGS_H */
