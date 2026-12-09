/*
 * decor.h - the decor: boulders, driftwood and castles, at fixed places on the
 * sand. They stand behind the fish and do not move, so unlike the plants they
 * need no update: a decor item only tells render.c which tiles to redraw when
 * it appears, goes or changes its detail, and decor_compose() draws whatever
 * lies inside the canvas it is given. How many of each and how detailed comes
 * from the settings.
 *
 * Author: Thomas Dzubin
 */
#ifndef DECOR_H
#define DECOR_H

#include "render.h"

void decor_apply_settings(int view_x);          /* call after a setting changed */
void decor_compose(Canvas *c, int view_x);

#endif /* DECOR_H */
