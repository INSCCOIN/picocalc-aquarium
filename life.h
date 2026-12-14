/*
 * life.h - life mode, a light Tamagotchi: fish get hungry and are fed with F,
 * grow from young to grown, have young when the sea is happy, and grow old;
 * snails lay eggs that hatch. Happiness rises with feeding and falls with
 * hunger. It is off by default (the LIFE MODE row), which keeps the calm sea
 * where nothing changes. Its state is kept on the SD card (OCEAN.LIF), saved
 * with the settings and every few minutes, and loaded with L.
 */
#ifndef LIFE_H
#define LIFE_H

#include "render.h"

int  life_on(void);
void life_tick(void);                   /* once a tick                      */
int  life_happiness(void);              /* 0..100                           */
void life_fed(void);                    /* a fish ate a flake               */
void life_pinch(void);                  /* a pinch of food was dropped      */
void life_notice(const char *text);     /* something happened: tell the user */
const char *life_take_notice(void);     /* the next thing to tell, or NULL  */
int  life_save(void);
int  life_load(void);                   /* 1 if a saved state was read      */
void life_compose(Canvas *ui);          /* the life box, screen coordinates */
void life_mark(void);                   /* redraw the life box              */

#endif /* LIFE_H */
