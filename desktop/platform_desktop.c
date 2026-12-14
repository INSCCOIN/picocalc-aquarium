/*
 * platform_desktop.c - platform.h for the Windows / Linux (SDL2) build. The
 * clock and sleep come from the shim's core; there is no BOOTSEL or UF2 Loader
 * on a PC, so both just close the program.
 *
 * Author: Thomas Dzubin
 */
#include <stdio.h>
#include <stdlib.h>

#include "pico/stdlib.h"            /* the shim's stand-in header */

#include "platform.h"

void plat_init(void)
{
    stdio_init_all();
    plat_io_init();             /* LCD and keyboard, in platform_starter.c */
}

uint32_t plat_now_ms(void)
{
    return to_ms_since_boot(get_absolute_time());
}

/* a computer has no battery reading to give */
bool plat_battery(int *percent, bool *charging)
{
    (void)percent;
    (void)charging;
    return false;
}

/* a PC has no second core to hand blocks to: they are sent at once */
int plat_core2_start(void)
{
    return 0;
}

void plat_blit_async(const uint16_t *pixels, int x, int y, int w, int h)
{
    plat_blit(pixels, x, y, w, h);
}

void plat_blit_wait(void)
{
}

uint32_t plat_now_us(void)
{
    return time_us_32();
}

void plat_sleep_ms(uint32_t ms)
{
    sleep_ms(ms);
}

/* Stored files: plain files in the current folder. */
int plat_store_read(const char *name, void *buf, int max)
{
    FILE *f = fopen(name, "rb");
    if (!f)
        return -1;
    int got = (int)fread(buf, 1, (size_t)max, f);
    fclose(f);
    return got;
}

int plat_store_write(const char *name, const void *buf, int len)
{
    FILE *f = fopen(name, "wb");
    if (!f)
        return 0;
    int put = (int)fwrite(buf, 1, (size_t)len, f);
    int closed = fclose(f);
    return put == len && closed == 0;
}

/* A file written in pieces: a plain file in the current folder. */
static FILE *piece_file;

int plat_file_create(const char *name)
{
    if (piece_file) {
        fclose(piece_file);
        piece_file = NULL;
    }
    FILE *probe = fopen(name, "rb");
    if (probe) {                        /* the name is taken */
        fclose(probe);
        return 0;
    }
    piece_file = fopen(name, "wb");
    return piece_file != NULL;
}

int plat_file_append(const void *buf, int n)
{
    return piece_file && fwrite(buf, 1, (size_t)n, piece_file) == (size_t)n;
}

int plat_file_close(void)
{
    if (!piece_file)
        return 0;
    int ok = fclose(piece_file) == 0;
    piece_file = NULL;
    return ok;
}

/* Sound: not made on the PC build yet; the program runs without it. */
int plat_sound_start(int rate_hz)
{
    (void)rate_hz;
    return 0;
}

int plat_sound_queued(void)
{
    return 0;
}

void plat_sound_write(const int16_t *samples, int n)
{
    (void)samples;
    (void)n;
}

void plat_sound_clear(void)
{
}

_Noreturn void plat_bootsel(void)
{
    exit(0);
}

_Noreturn void plat_exit_to_loader(void)
{
    exit(0);
}
