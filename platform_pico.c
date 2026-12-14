/*
 * platform_pico.c - platform.h on the Raspberry Pi Pico SDK (PicoCalc
 * firmware, RP2040 and RP2350).
 *
 * Author: Thomas Dzubin
 */
#include <stdbool.h>

#include "pico/stdlib.h"
#include "pico/bootrom.h"
#include "hardware/watchdog.h"
#include "hardware/pwm.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include "pico/multicore.h"

#include "filesystem.h"     /* fs_init() and FatFs (picocalc-text-starter, Blair Leduc) */
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "southbridge.h"        /* the controller's bus, address and registers */
#include "sdcard.h"         /* sd_card_present() */

#include "platform.h"
#include "platform_pico_const.h"

void plat_init(void)
{
    stdio_init_all();
    plat_io_init();             /* LCD and keyboard, in platform_starter.c */
}

uint32_t plat_now_ms(void)
{
    return to_ms_since_boot(get_absolute_time());
}

uint32_t plat_now_us(void)
{
    return time_us_32();
}

void plat_sleep_ms(uint32_t ms)
{
    sleep_ms(ms);
}

/* ===================================================================== */
/*  The second core: it sends blocks of pixels to the LCD while the first */
/*  draws the next one. The LCD is on its own SPI bus (the SD card has    */
/*  the other), and nothing else touches it while a block is in flight.   */
/* ===================================================================== */
static const uint16_t *volatile job_px;
static volatile int job_x, job_y, job_w, job_h;
static bool core2_on, job_busy;

static void core2_main(void)
{
    for (;;) {
        (void)multicore_fifo_pop_blocking();        /* a block is ready   */
        plat_blit(job_px, job_x, job_y, job_w, job_h);
        multicore_fifo_push_blocking(1);            /* it has been sent   */
    }
}

int plat_core2_start(void)
{
    if (!core2_on) {
        multicore_launch_core1(core2_main);
        core2_on = true;
    }
    return 1;
}

void plat_blit_wait(void)
{
    if (job_busy) {
        (void)multicore_fifo_pop_blocking();
        job_busy = false;
    }
}

void plat_blit_async(const uint16_t *pixels, int x, int y, int w, int h)
{
    if (!core2_on) {
        plat_blit(pixels, x, y, w, h);
        return;
    }
    plat_blit_wait();
    job_px = pixels;
    job_x = x;
    job_y = y;
    job_w = w;
    job_h = h;
    job_busy = true;
    __dmb();
    multicore_fifo_push_blocking(0);
}

/* ===================================================================== */
/*  Stored files: the root folder of the SD card                          */
/* ===================================================================== */
int plat_store_read(const char *name, void *buf, int max)
{
    fs_init();                          /* sets up the card, mounts on use */
    if (!sd_card_present())
        return -1;

    for (int t = 0; t < STORE_TRIES; t++) {
        FIL f;
        UINT got = 0;
        FRESULT r = f_open(&f, name, FA_READ);

        if (r == FR_NO_FILE || r == FR_NO_PATH)
            return -1;                  /* nothing saved yet */
        if (r != FR_OK)
            continue;
        r = f_read(&f, buf, (UINT)max, &got);
        f_close(&f);
        if (r == FR_OK)
            return (int)got;
    }
    return -1;
}

int plat_store_write(const char *name, const void *buf, int len)
{
    fs_init();
    if (!sd_card_present())
        return 0;

    for (int t = 0; t < STORE_TRIES; t++) {
        FIL f;
        UINT put = 0;

        if (f_open(&f, name, FA_WRITE | FA_CREATE_ALWAYS) != FR_OK)
            continue;
        FRESULT w = f_write(&f, buf, (UINT)len, &put);
        FRESULT c = f_close(&f);

        if (w == FR_OK && c == FR_OK && put == (UINT)len)
            return 1;
    }
    return 0;
}

/* A file written in pieces (the screen snapshot) */
static FIL  piece_file;
static bool piece_open;

int plat_file_create(const char *name)
{
    fs_init();
    if (!sd_card_present())
        return 0;
    if (piece_open) {
        f_close(&piece_file);
        piece_open = false;
    }
    if (f_open(&piece_file, name, FA_WRITE | FA_CREATE_NEW) != FR_OK)
        return 0;
    piece_open = true;
    return 1;
}

int plat_file_append(const void *buf, int n)
{
    UINT put = 0;

    if (!piece_open)
        return 0;
    return f_write(&piece_file, buf, (UINT)n, &put) == FR_OK && put == (UINT)n;
}

int plat_file_close(void)
{
    if (!piece_open)
        return 0;
    piece_open = false;
    return f_close(&piece_file) == FR_OK;
}

/* ===================================================================== */
/*  Sound: PWM on GP26 / GP27 fed by DMA from a ring                      */
/* ===================================================================== */
#define RING_MASK (SOUND_RING_FRAMES - 1)

_Static_assert((1u << SOUND_RING_BITS) == SOUND_RING_FRAMES * 4,
               "the ring size and SOUND_RING_BITS disagree");

static uint32_t sound_ring[SOUND_RING_FRAMES]
    __attribute__((aligned(SOUND_RING_FRAMES * 4)));
static int      sound_dma = -1;
static int      sound_wr;               /* next frame to write             */
static uint32_t sound_written;          /* frames written since the start  */
static uint32_t sound_played_base;      /* frames played before this run of
                                         * the DMA count (it ends after
                                         * hours and is started again)    */
static uint32_t sound_silence;          /* the word for no sound           */
static int      sound_mid, sound_swing; /* middle PWM level, and how far   */

/* the ring frame the DMA channel will play next */
static int sound_read_index(void)
{
    return (int)((dma_hw->ch[sound_dma].read_addr - (uint32_t)sound_ring) >> 2)
           & RING_MASK;
}

int plat_sound_start(int rate_hz)
{
    if (sound_dma >= 0)
        return 1;

    uint slice = pwm_gpio_to_slice_num(SOUND_PIN_LEFT);
    int wrap = (int)(clock_get_hz(clk_sys) / (uint32_t)rate_hz) - 1;

    sound_mid = wrap / 2;
    sound_swing = sound_mid - SOUND_PWM_MARGIN;
    sound_silence = ((uint32_t)sound_mid << 16) | (uint32_t)sound_mid;

    /* silence, with the first frames rising from 0 so the start is no click */
    for (int i = 0; i < SOUND_RING_FRAMES; i++)
        sound_ring[i] = sound_silence;
    for (int i = 0; i < SOUND_START_RAMP_FRAMES; i++) {
        uint32_t lvl = (uint32_t)(sound_mid * i / SOUND_START_RAMP_FRAMES);
        sound_ring[i] = (lvl << 16) | lvl;
    }
    sound_wr = SOUND_START_RAMP_FRAMES;
    sound_written = SOUND_START_RAMP_FRAMES;
    sound_played_base = 0;

    gpio_set_function(SOUND_PIN_LEFT, GPIO_FUNC_PWM);
    gpio_set_function(SOUND_PIN_RIGHT, GPIO_FUNC_PWM);
    pwm_config pc = pwm_get_default_config();
    pwm_config_set_clkdiv_int(&pc, 1);
    pwm_config_set_wrap(&pc, (uint16_t)wrap);
    pwm_init(slice, &pc, false);
    pwm_set_both_levels(slice, 0, 0);

    int ch = dma_claim_unused_channel(false);
    if (ch < 0)
        return 0;
    dma_channel_config dc = dma_channel_get_default_config((uint)ch);
    channel_config_set_transfer_data_size(&dc, DMA_SIZE_32);
    channel_config_set_read_increment(&dc, true);
    channel_config_set_write_increment(&dc, false);
    channel_config_set_ring(&dc, false, SOUND_RING_BITS);   /* ring on reads */
    channel_config_set_dreq(&dc, pwm_get_dreq(slice));
    dma_channel_configure((uint)ch, &dc, &pwm_hw->slice[slice].cc, sound_ring,
                          SOUND_DMA_COUNT, true);
    pwm_set_enabled(slice, true);
    sound_dma = ch;
    return 1;
}

/* frames played since the start (the DMA count runs for hours, then ends) */
static uint32_t sound_played(void)
{
    if (!dma_channel_is_busy((uint)sound_dma)) {
        sound_played_base += SOUND_DMA_COUNT;
        dma_channel_set_trans_count((uint)sound_dma, SOUND_DMA_COUNT, true);
    }
    return sound_played_base +
           (SOUND_DMA_COUNT - (dma_hw->ch[sound_dma].transfer_count & SOUND_DMA_COUNT));
}

/* frames waiting to be played. If the player has run dry and gone on into
 * the silence behind the queue, start again just ahead of where it is. */
int plat_sound_queued(void)
{
    if (sound_dma < 0)
        return 0;

    uint32_t played = sound_played();
    int queued = (int)(sound_written - played);

    if (queued < 0) {
        int rd = sound_read_index();
        for (int i = 0; i < SOUND_RESYNC_FRAMES; i++)
            sound_ring[(rd + i) & RING_MASK] = sound_silence;
        sound_wr = (rd + SOUND_RESYNC_FRAMES) & RING_MASK;
        sound_written = played + SOUND_RESYNC_FRAMES;
        queued = SOUND_RESYNC_FRAMES;
    }
    return queued;
}

void plat_sound_clear(void)
{
    if (sound_dma < 0)
        return;

    for (int i = 0; i < SOUND_RING_FRAMES; i++)
        sound_ring[i] = sound_silence;
    uint32_t played = sound_played();
    sound_wr = (sound_read_index() + SOUND_RESYNC_FRAMES) & RING_MASK;
    sound_written = played + SOUND_RESYNC_FRAMES;
}

void plat_sound_write(const int16_t *samples, int n)
{
    if (sound_dma < 0)
        return;

    int w = sound_wr;
    for (int i = 0; i < n; i++) {
        int lvl = sound_mid + (((int)samples[i] * sound_swing) >> 15);
        sound_ring[w] = ((uint32_t)lvl << 16) | (uint32_t)lvl;
        w = (w + 1) & RING_MASK;
    }
    sound_wr = w;
    sound_written += (uint32_t)n;

    /* Everything in the ring that is not waiting to be played is silence,
     * so a late program makes a gap and never repeats old sound. */
    int free_frames = (sound_read_index() - w - 1) & RING_MASK;
    for (int i = 0; i < free_frames - SOUND_GAP_FRAMES; i++)
        sound_ring[(w + i) & RING_MASK] = sound_silence;
}

/* Free a link that was left half way through a transfer: clock the other end
 * until it lets go of the data line, send a stop and start the driver again */
static void link_reset(void)
{
    int i;

    i2c_deinit(SB_I2C);
    gpio_init(SB_SDA);              /* inputs; driving one pulls it low */
    gpio_init(SB_SCL);
    gpio_pull_up(SB_SDA);
    gpio_pull_up(SB_SCL);
    sleep_us(LINK_HALF_CLOCK_US);
    for (i = 0; i < LINK_RESET_CLOCKS && !gpio_get(SB_SDA); i++) {
        gpio_set_dir(SB_SCL, GPIO_OUT);
        sleep_us(LINK_HALF_CLOCK_US);
        gpio_set_dir(SB_SCL, GPIO_IN);
        sleep_us(LINK_HALF_CLOCK_US);
    }
    gpio_set_dir(SB_SCL, GPIO_OUT);
    sleep_us(LINK_HALF_CLOCK_US);
    gpio_set_dir(SB_SDA, GPIO_OUT);
    sleep_us(LINK_HALF_CLOCK_US);
    gpio_set_dir(SB_SCL, GPIO_IN);
    sleep_us(LINK_HALF_CLOCK_US);
    gpio_set_dir(SB_SDA, GPIO_IN);
    sleep_us(LINK_HALF_CLOCK_US);

    i2c_init(SB_I2C, SB_BAUDRATE);
    gpio_set_function(SB_SCL, GPIO_FUNC_I2C);
    gpio_set_function(SB_SDA, GPIO_FUNC_I2C);
}

bool plat_battery(int *percent, bool *charging)
{
    uint8_t reg = SB_REG_BAT, reply[2], raw;
    int level;

    /* Ask, wait, then read the reply: the register number and its value. The
     * starter's sb_read_battery() has no wait and short time limits; this is
     * the way that has been tried on the board. */
    if (i2c_write_timeout_us(SB_I2C, SB_ADDR, &reg, 1, false, REGISTER_TIMEOUT_US) != 1) {
        link_reset();
        return false;
    }
    sleep_ms(BATTERY_REPLY_GAP_MS);
    if (i2c_read_timeout_us(SB_I2C, SB_ADDR, reply, 2, false, REGISTER_TIMEOUT_US) != 2) {
        link_reset();
        return false;
    }
    raw = reply[1];
    level = raw & BATTERY_PERCENT_MASK;
    if (reply[0] != SB_REG_BAT || raw == 0 || level > BATTERY_PERCENT_MAX)
        return false;
    *percent = level;
    *charging = (raw & BATTERY_CHARGING_BIT) != 0;
    return true;
}

_Noreturn void plat_bootsel(void)
{
    reset_usb_boot(0, 0);
    for (;;)
        tight_loop_contents();
}

_Noreturn void plat_exit_to_loader(void)
{
    watchdog_hw->scratch[LOADER_SCRATCH_MODE] = LOADER_BOOT_MODE_SD;
    watchdog_hw->scratch[LOADER_SCRATCH_ARGUMENT] = 0;
    watchdog_hw->scratch[LOADER_SCRATCH_MAGIC] = LOADER_COMMAND_MAGIC;
    watchdog_reboot(0, 0, LOADER_REBOOT_DELAY_MS);
    for (;;)
        tight_loop_contents();      /* the reboot comes in a few ms */
}
