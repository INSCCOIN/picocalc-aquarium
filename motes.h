/*
 * motes.h - marine snow: specks that sink slowly through the water near the
 * view and drift with the current. They live only round the view (that is
 * all anyone sees), so a few dozen are enough. At night, at detail 2, some
 * glow and twinkle.
 */
#ifndef MOTES_H
#define MOTES_H

#include <stdint.h>

#include "render.h"

void motes_reseed(uint32_t seed);
void motes_apply_settings(void);
void motes_view_moved(int view_x, int view_y);
void motes_update(int view_x, int view_y);
void motes_compose(Canvas *c, int shift, int glow_pass);

#endif /* MOTES_H */
