/*
 * decor.h - the fixed things of the sea floor: rocks, brain coral, branching
 * coral, shipwrecks, vents and caves, where the layout says. Nothing here moves, so
 * the only cost is redrawing where something passes in front.
 *
 * Author: Thomas Dzubin (the aquarium's decor); the ocean rework builds on it.
 */
#ifndef DECOR_H
#define DECOR_H

#include "render.h"

void decor_apply_settings(void);        /* call after a setting changed      */
void decor_rebuild(void);               /* after the layout changed          */
void decor_compose(Canvas *c, int shift);

/* the vents: how many there are, and the mouth of each */
int  decor_vent_count(void);
void decor_vent(int i, int *x, int *y);

/* a moray's home: the hole of the n-th shipwreck, or under a rock; 0 if
 * there is nowhere. dir is the way it faces out (+1 right, -1 left). */
int  decor_eel_home(int n, int *x, int *y, int *dir);

/* caves: how many, and the i-th one's hollow: the middle of its floor,
 * its half width and its height */
int  decor_coral_count(void);           /* brain and branching corals      */
void decor_coral(int i, int *x, int *y);    /* a point on its top          */
int  decor_cave_count(void);
void decor_cave(int i, int *x, int *y, int *hx, int *h);

/* blennies' perches: the tops of rocks and brain coral */
int  decor_perch_count(void);
void decor_perch(int i, int *x, int *y);

#endif /* DECOR_H */
