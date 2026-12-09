/*
 * platform_pico_const.h - constants for platform_pico.c: leaving the program
 * for the PicoCalc UF2 Loader (pelrun/uf2loader).
 *
 * The loader has no call for an app to use, but its own menu hands commands to
 * its start-up code through the chip's watchdog scratch registers, which
 * survive a watchdog reboot: scratch 0 holds a magic number, 1 the boot mode,
 * 2 an argument. Asking for boot mode "SD" and then rebooting makes the loader
 * show its menu again. If the program was flashed straight to the chip with no
 * loader, nothing reads the request and the program simply restarts.
 *
 * Author: Thomas Dzubin
 */
#ifndef PLATFORM_PICO_CONST_H
#define PLATFORM_PICO_CONST_H

#define LOADER_COMMAND_MAGIC      0xE98CC638u /* PICOCALC_BL_MAGIC in the loader's proginfo.h */
#define LOADER_BOOT_MODE_SD       1           /* BOOT_SD: load the menu from the SD card */
#define LOADER_SCRATCH_MAGIC      0
#define LOADER_SCRATCH_MODE       1
#define LOADER_SCRATCH_ARGUMENT   2

/* The watchdog reboot happens this many ms after it is requested. */
#define LOADER_REBOOT_DELAY_MS    10

/* Sound: the speakers are on GP26 (left) and GP27 (right), the two outputs of
 * one PWM slice, so one 32-bit write sets both. A DMA channel copies a ring of
 * such words into the slice, paced by the slice's wrap, so the program only has
 * to keep the ring filled. The ring size in bytes is 2 to the power
 * SOUND_RING_BITS, and its address must be a multiple of that. The PWM period
 * is the sample period (32 kHz is well above hearing, so there is no whine). */
#define SOUND_PIN_LEFT          26
#define SOUND_PIN_RIGHT         27
#define SOUND_RING_FRAMES       4096
#define SOUND_RING_BITS         14
#define SOUND_DMA_COUNT         0x0FFFFFFFu  /* transfers per run (28 bits,
                                              * the most the RP2350 takes;
                                              * about 2 hours of sound)      */
#define SOUND_RESYNC_FRAMES     64      /* lead when starting over after a dry spell */
#define SOUND_GAP_FRAMES        4       /* kept clear of the DMA read point */
#define SOUND_START_RAMP_FRAMES 1024    /* the level rises to the middle    */
#define SOUND_PWM_MARGIN        8       /* PWM counts kept off each end     */

/* The battery level is a register of the keyboard controller: ask for it,
 * wait a moment, read the reply (the register number and its value). The
 * low seven bits are the percentage and the top bit says it is charging. */
#define BATTERY_PERCENT_MASK      0x7F
#define BATTERY_CHARGING_BIT      0x80
#define BATTERY_PERCENT_MAX       100
#define BATTERY_REPLY_GAP_MS      16
#define REGISTER_TIMEOUT_US        60000   /* each half; the sound ring holds more */
/* Freeing a stuck link by hand */
#define LINK_RESET_CLOCKS         9
#define LINK_HALF_CLOCK_US        50

/* SD writes and reads fail now and then on the real card, so each stored
 * file operation is tried this many times. */
#define STORE_TRIES               3

#endif /* PLATFORM_PICO_CONST_H */
