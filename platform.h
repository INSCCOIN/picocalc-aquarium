/*
 * platform.h - everything aquarium.c, render.c and tank.c need from the
 * machine and the operating system: starting the runtime, the display, the
 * keyboard, a clock, sleeping, the font, and the two ways of leaving the
 * program. Each platform supplies its own implementation:
 *
 *     clock, sleep, BOOTSEL, loader,  platform_pico.c (PicoCalc firmware)
 *     stored files                    desktop/platform_desktop.c (Windows, Linux)
 *     display, keyboard, font         platform_starter.c (both; it uses the
 *                                     picocalc-text-starter drivers, which the
 *                                     desktop shim re-implements)
 *
 * Author: Thomas Dzubin
 */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

void     plat_init(void);               /* start runtime, LCD, keyboard        */
uint32_t plat_now_ms(void);             /* milliseconds since start (wraps)    */
bool     plat_battery(int *percent, bool *charging);   /* false: no reading  */
uint32_t plat_now_us(void);             /* microseconds since start (wraps)    */
void     plat_sleep_ms(uint32_t ms);    /* wait; the platform keeps running    */

/* Called by plat_init() on each platform (platform_starter.c). */
void     plat_io_init(void);            /* start the LCD and the keyboard      */

/* Send a block of RGB565 pixels (row by row, w * h of them) to the screen. */
void plat_blit(const uint16_t *pixels, int x, int y, int w, int h);

/* The same, handed to the second core when there is one, so the next block
 * can be drawn while this one is sent. The pixels must stay untouched until
 * plat_blit_wait() has returned; only one block is in flight at a time.
 * plat_core2_start() starts the second core and returns 1 if there is one
 * (on a PC there is none, and plat_blit_async() simply sends at once). */
int  plat_core2_start(void);
void plat_blit_async(const uint16_t *pixels, int x, int y, int w, int h);
void plat_blit_wait(void);

/* Keyboard. Fetches the next event, or returns 0 when there is none. *code is
 * a PK_ value or a plain ASCII character; *down is 1 for a press (or the key
 * repeating) and 0 for a release. Bare shift, control and alt keys, and keys
 * this program has no use for, are never reported. */
#define PK_LEFT   0x101         /* all above 0xFF, clear of ASCII and of  */
#define PK_RIGHT  0x102         /* the keyboard's own codes               */
#define PK_UP     0x103
#define PK_DOWN   0x104
#define PK_ENTER  0x105
#define PK_ESC    0x106
#define PK_TAB    0x107
#define PK_BKSP   0x108
#define PK_DEL    0x109
#define PK_F1     0x111
#define PK_F2     0x112
#define PK_F3     0x113
#define PK_F4     0x114
#define PK_F5     0x115
int plat_key_poll(int *code, int *down);

/* Small named files that survive between runs (the settings). On the
 * PicoCalc they are files in the root folder of the SD card; on a PC, files in
 * the current folder. plat_store_read() returns the number of bytes read, or
 * -1 if there is no such file (or no card). plat_store_write() replaces the
 * file and returns 1 if it wrote all of it, otherwise 0. */
int plat_store_read(const char *name, void *buf, int max);
int plat_store_write(const char *name, const void *buf, int len);

/* Sound output: a stream of mono 16-bit samples, played at a fixed rate with
 * no help from the program once they are queued. plat_sound_start() returns
 * 1 if there is sound hardware (0 on a platform without it, and then the
 * other calls do nothing). plat_sound_queued() is how many samples are waiting
 * to be played; plat_sound_write() adds n more at the end. If the queue runs
 * dry the output is silent, never a repeat of old sound. */
int  plat_sound_start(int rate_hz);
int  plat_sound_queued(void);
void plat_sound_write(const int16_t *samples, int n);

/* One new file written a piece at a time (a screen snapshot is too big to
 * hold in memory). plat_file_create() makes a file in the root folder of the
 * SD card (on a PC, the current folder) and fails if the name is taken or
 * there is no card; only one file is open at a time. Each call returns 1 on
 * success. A file whose write failed is closed with plat_file_close() too. */
int plat_file_create(const char *name);
int plat_file_append(const void *buf, int n);
int plat_file_close(void);

/* Drop everything queued and play silence. Call it before a wait of more than
 * about a tenth of a second (an SD card write): a stream that is not refilled
 * for longer than the platform's buffer would otherwise repeat the last sound
 * in a loop. */
void plat_sound_clear(void);

/* The 8 x 10 pixel font: ten bytes for a character, the top row first, the
 * leftmost pixel in the top bit of each byte. */
#define GLYPH_W 8
#define GLYPH_H 10
const uint8_t *plat_glyph(unsigned char ch);

/* Leave the program. Neither one returns. On the PicoCalc, plat_bootsel()
 * opens the USB drive (BOOTSEL) mode and plat_exit_to_loader() goes back to
 * the UF2 Loader menu; on a PC both just exit. */
_Noreturn void plat_bootsel(void);
_Noreturn void plat_exit_to_loader(void);

#endif /* PLATFORM_H */
