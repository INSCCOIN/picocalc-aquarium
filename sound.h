/*
 * sound.h - the sounds of the ocean, all made as they are needed (no
 * recording). Bubbles from the vents plop: a sine that rises a little in
 * pitch while its level dies away, higher for a smaller bubble, and only a
 * share of them are heard (SOUND_KEEP_PERCENT). Food lands with soft plinks.
 * Now and then snapping shrimp crackle and a whale sings far off. Two quiet
 * beds run all the time: the surf, swelling like waves, and a swish that
 * follows the water current. Everything is mixed in a few voices and handed to the
 * platform's sound stream. Each kind can be switched off in the sound page of
 * the settings (the ROW_SND_ rows). There is no volume setting: the PicoCalc
 * has its own volume control.
 *
 * Author: Thomas Dzubin
 */
#ifndef SOUND_H
#define SOUND_H

void sound_init(void);                  /* start the sound stream, once      */
void sound_event(int kind, int radius); /* a sound the sea causes: SOUND_BLOOP
                                         * or SOUND_PIP (radius of the bubble),
                                         * or SOUND_FEED                     */
void sound_preview(int row);            /* play the sound of a ROW_SND_ row now,
                                         * whether it is on or off           */
void sound_set_current(int strength);   /* 0..255, the water current now:
                                         * the swish follows it              */
void sound_update(void);                /* keep the stream fed; call often   */
void sound_hush(void);                  /* silence at once; call before a
                                         * long wait such as an SD write    */

#endif /* SOUND_H */
