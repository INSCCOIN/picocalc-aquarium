/*
 * edit.h - edit mode (E): change what stands where on the sea floor. A marker
 * on the sand moves with Left and Right (the view follows it); Tab picks the
 * kind, Enter puts one there, Backspace or Del takes away the nearest shown
 * item, S saves the layout to the SD card, R puts the starting layout back,
 * and E or Esc leaves. The fish keep swimming meanwhile.
 */
#ifndef EDIT_H
#define EDIT_H

#include "render.h"

void edit_open(void);
int  edit_is_open(void);
int  edit_key(int code, int down);      /* 1 if the key was used           */
void edit_update(void);                 /* once a tick, while open         */
void edit_compose(Canvas *ui);          /* the marker and the box, screen
                                         * coordinates                     */
const char *edit_take_notice(void);     /* something to tell, or NULL      */

#endif /* EDIT_H */
