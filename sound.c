/*
 * sound.c - the sounds of the ocean (see sound.h). Portable C, integer only:
 * the stream goes out through plat_sound_*().
 *
 * A plop is a voice: a phase that runs round a sine table at a pitch that
 * climbs for the first few milliseconds, and a level that is multiplied by a
 * number just under 1 for every sample, so it dies away. The two beds, a
 * filter's trickle and a swish that follows the current, are white noise
 * through a band (a high pass and two low passes, so steeper at the top), at a
 * level that moves slowly: the surf swells like waves. Sounds that come by
 * themselves (a crackle of snapping shrimp, a whale's song far off) have a
 * timer each, and the later clicks of a crackle, the later notes of a song
 * and the pip after a preview bloop wait in a short list. A whale's note
 * fades in (attack) and glides in pitch, up or down. When nothing sounds,
 * silence is queued.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>

#include "platform.h"
#include "aquarium_const.h"
#include "settings.h"
#include "sound.h"

typedef struct {
    uint32_t phase;         /* position round the sine, 2^32 per cycle   */
    uint32_t step;          /* added to the phase every sample           */
    int32_t  step_rise;     /* added to the step while the pitch climbs  */
    int32_t  rise_left;     /* samples of climbing still to go           */
    int32_t  level;         /* 1/32768                                   */
    int32_t  decay;         /* level multiplied by this/32768 each sample */
    int32_t  attack_left;   /* samples of fading in still to go          */
    int32_t  attack_step;   /* added to the level while it fades in      */
    uint8_t  live;
} Voice;

typedef struct {
    int32_t delay;          /* samples to go; 0 when the slot is free    */
    uint8_t kind;
    uint8_t radius;         /* of a bubble; the note of a whale          */
} Pending;

static Voice    voices[SOUND_VOICES];
static Pending  pending[SOUND_PENDING_MAX];
static int      sound_on;                   /* the platform has sound      */
static int16_t  sine_table[1 << SOUND_SINE_BITS];
static int16_t  chunk[SOUND_CHUNK];
static uint32_t rng = 2463534242u;

static int32_t  t_snap, t_whale;            /* samples to the next one     */
static int32_t  preview_filter, preview_swish;  /* samples of a bed preview */

static int      cur_target;                 /* the current, 0..255         */
static int32_t  swish_s16;                  /* it, smoothed, times 16      */
static uint16_t lfo1, lfo2;                 /* the trickle's slow swell    */
static int32_t  f_hi, f_hi2, f_lo;          /* the trickle's low passes    */
static int32_t  s_hi, s_hi2, s_lo;          /* the swish's                 */
static int32_t  filter_prev, swish_prev;    /* bed levels at the last chunk */

static uint32_t rnd(void)
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
}

/* a number from lo to hi, both included */
static int rnd_between(int lo, int hi)
{
    return lo + (int)(rnd() % (uint32_t)(hi - lo + 1));
}

static int32_t ms_to_samples(int ms)
{
    return (int32_t)ms * (SOUND_RATE / 1000);
}

/* the table is a sine, made from two parabolas with a correction (the error
 * is about a tenth of a percent) */
static void make_sine_table(void)
{
    int n = 1 << SOUND_SINE_BITS;
    int h = n / 2;                                  /* entries in a half cycle */

    for (int i = 0; i < n; i++) {
        int ph = i & (h - 1);                       /* 0 .. h - 1            */
        int y = (int)(131072L * ph * (h - ph) / (h * h));   /* parabola, Q15 */
        int y2 = (y * y) >> 15;
        y = y + ((7373 * (y2 - y)) >> 15);          /* the correction        */
        if (y > 32767)
            y = 32767;
        sine_table[i] = (int16_t)((i < h) ? y : -y);
    }
}

static void rearm(int32_t *t, int min_ms, int max_ms)
{
    *t = ms_to_samples(rnd_between(min_ms, max_ms));
}

void sound_init(void)
{
    make_sine_table();
    rearm(&t_snap, SNAP_MIN_MS, SNAP_MAX_MS);
    rearm(&t_whale, WHALE_MIN_MS / 3, WHALE_MAX_MS / 2);
    sound_on = plat_sound_start(SOUND_RATE);
}

/* ===================================================================== */
/*  Starting voices                                                       */
/* ===================================================================== */
static Voice *free_voice(void)
{
    for (int i = 0; i < SOUND_VOICES; i++)
        if (!voices[i].live)
            return &voices[i];
    return 0;                           /* every voice is busy             */
}

static void start_sine(const SineSound *s, int hz, int jitter)
{
    Voice *v = free_voice();
    if (!v)
        return;                         /* this sound is left out          */

    /* a little different each time */
    if (jitter) {
        int spread = 2 * SOUND_JITTER_PERCENT + 1;
        hz = hz * (100 - SOUND_JITTER_PERCENT + (int)(rnd() % (uint32_t)spread)) / 100;
    }

    /* 2^32 / SOUND_RATE is the phase step for one hertz */
    uint32_t per_hz = (uint32_t)(((uint64_t)1 << 32) / SOUND_RATE);
    v->phase = 0;
    v->step = (uint32_t)hz * per_hz;
    v->rise_left = ms_to_samples(s->rise_ms);
    v->step_rise = (int32_t)((int64_t)v->step * s->rise_percent / 100 /
                             (v->rise_left ? v->rise_left : 1));
    v->decay = 32768 - 32768 / ms_to_samples(s->tau_ms);
    v->attack_left = ms_to_samples(s->attack_ms);
    if (v->attack_left > 0) {
        v->level = SOUND_END_LEVEL + 1;
        v->attack_step = (s->amp - v->level) / v->attack_left;
    } else {
        v->level = s->amp;
        v->attack_step = 0;
    }
    v->live = 1;
}

static void schedule(int kind, int radius, int ms)
{
    for (int i = 0; i < SOUND_PENDING_MAX; i++) {
        if (pending[i].delay == 0) {
            pending[i].delay = ms_to_samples(ms);
            pending[i].kind = (uint8_t)kind;
            pending[i].radius = (uint8_t)radius;
            return;
        }
    }
}

/* sound one kind now (the settings have been looked at already) */
static void play(int kind, int radius)
{
    SineSound s;

    switch (kind) {
    case SOUND_BLOOP:
        s.hz = BLOOP_HZ[radius]; s.amp = BLOOP_AMP; s.tau_ms = BLOOP_TAU_MS;
        s.rise_percent = BLOOP_RISE_PERCENT; s.rise_ms = BLOOP_RISE_MS;
        s.attack_ms = 0;
        start_sine(&s, s.hz, 1);
        break;
    case SOUND_PIP:
        s.hz = PIP_HZ[radius]; s.amp = PIP_AMP; s.tau_ms = PIP_TAU_MS;
        s.rise_percent = PIP_RISE_PERCENT; s.rise_ms = PIP_RISE_MS;
        s.attack_ms = 0;
        start_sine(&s, s.hz, 1);
        break;
    case SOUND_SNAP:                    /* one click; radius > 0: a crackle */
        start_sine(&SOUND_SNAP_VOICE, SOUND_SNAP_VOICE.hz, 1);
        if (radius > 0) {
            int ms = 0;

            for (int k = rnd_between(SNAP_BURST_MIN, SNAP_BURST_MAX); k > 1; k--) {
                ms += rnd_between(SNAP_GAP_MAX_MS / 4, SNAP_GAP_MAX_MS);
                schedule(SOUND_SNAP, 0, ms);
            }
        }
        break;
    case SOUND_WHALE:                   /* radius: the note; 0 starts a song */
        start_sine(&WHALE_NOTE[radius], WHALE_NOTE[radius].hz, 0);
        if (radius == 0)
            for (int k = 1; k < WHALE_NOTES; k++)
                schedule(SOUND_WHALE, k, WHALE_GAP_MS[k]);
        break;
    case SOUND_FEED:                    /* a few soft plinks as flakes land */
        start_sine(&SOUND_FEED_VOICE, SOUND_FEED_VOICE.hz, 1);
        if (radius == 0) {
            schedule(SOUND_FEED, 1, 70);
            schedule(SOUND_FEED, 1, 150);
            schedule(SOUND_FEED, 1, 260);
        }
        break;
    }
}

/* ===================================================================== */
/*  Events from the tank                                                  */
/* ===================================================================== */
void sound_event(int kind, int radius)
{
    if (!sound_on)
        return;

    switch (kind) {
    case SOUND_BLOOP:
    case SOUND_PIP:
        if (!settings_count(ROW_SND_PLOPS))
            return;
        if ((int)(rnd() % 100u) >= SOUND_KEEP_PERCENT)
            return;                     /* only some bubbles are heard     */
        if (radius < 1)
            radius = 1;
        if (radius > BUBBLE_R_MAX)
            radius = BUBBLE_R_MAX;
        play(kind, radius);
        break;
    case SOUND_FEED:
        if (settings_count(ROW_SND_PLOPS))
            play(SOUND_FEED, 0);
        break;
    }
}

void sound_set_current(int strength)
{
    cur_target = strength;
}

/* the sound of one row of the sound page, to judge it by ear */
void sound_preview(int row)
{
    if (!sound_on)
        return;

    switch (row) {
    case ROW_SND_PLOPS:
        play(SOUND_BLOOP, PREVIEW_BUBBLE_R);
        schedule(SOUND_PIP, PREVIEW_BUBBLE_R, PREVIEW_PIP_GAP_MS);
        break;
    case ROW_SND_SURF:
        preview_filter = ms_to_samples(2 * BED_PREVIEW_MS);
        break;
    case ROW_SND_SWISH:
        preview_swish = ms_to_samples(BED_PREVIEW_MS);
        break;
    case ROW_SND_SNAP:
        play(SOUND_SNAP, 1);
        break;
    case ROW_SND_WHALE:
        play(SOUND_WHALE, 0);
        break;
    }
}

/* ===================================================================== */
/*  Things that come by themselves                                        */
/* ===================================================================== */
static void run_timers(int n)
{
    for (int i = 0; i < SOUND_PENDING_MAX; i++) {
        if (pending[i].delay == 0)
            continue;
        pending[i].delay -= n;
        if (pending[i].delay <= 0) {
            pending[i].delay = 0;
            play(pending[i].kind, pending[i].radius);
        }
    }
    if (preview_filter > 0)
        preview_filter -= n;
    if (preview_swish > 0)
        preview_swish -= n;

    t_snap -= n;
    if (t_snap <= 0) {
        rearm(&t_snap, SNAP_MIN_MS, SNAP_MAX_MS);
        if (settings_count(ROW_SND_SNAP) && settings_count(ROW_SHRIMP))
            play(SOUND_SNAP, 1);
    }
    t_whale -= n;
    if (t_whale <= 0) {
        rearm(&t_whale, WHALE_MIN_MS, WHALE_MAX_MS);
        if (settings_count(ROW_SND_WHALE))
            play(SOUND_WHALE, 0);
    }
}

/* ===================================================================== */
/*  Making the stream                                                     */
/* ===================================================================== */
/* the level of the trickle and of the swish for the next chunk */
static void bed_levels(int32_t *filter, int32_t *swish)
{
    int s1 = sine_table[(lfo1 >> 8) & 255];
    int s2 = sine_table[(lfo2 >> 8) & 255];
    int amount = FILTER_BASE + ((s1 * FILTER_SWELL) >> 15) +
                 ((s2 * FILTER_SWELL) >> 15);

    lfo1 = (uint16_t)(lfo1 + FILTER_LFO1);
    lfo2 = (uint16_t)(lfo2 + FILTER_LFO2);
    *filter = (settings_count(ROW_SND_SURF) || preview_filter > 0)
              ? FILTER_LEVEL * amount / 256 : 0;

    int strength = cur_target;
    if (preview_swish > 0 && strength < SWISH_PREVIEW_STRENGTH)
        strength = SWISH_PREVIEW_STRENGTH;
    swish_s16 += (strength * 16 - swish_s16) / (1 << SWISH_SMOOTH_SHIFT);
    *swish = (settings_count(ROW_SND_SWISH) || preview_swish > 0)
             ? SWISH_LEVEL * (swish_s16 >> 4) / 256 : 0;
}

static void make_chunk(int n)
{
    int32_t f_end, s_end;

    run_timers(n);
    bed_levels(&f_end, &s_end);

    /* the bed levels glide from where the last chunk ended */
    int32_t f_acc = filter_prev * 256, f_step = ((f_end - filter_prev) * 256) / n;
    int32_t s_acc = swish_prev * 256,  s_step = ((s_end - swish_prev) * 256) / n;

    for (int i = 0; i < n; i++) {
        uint32_t r = rnd();
        int32_t n1 = (int32_t)(r >> 16) - 32768;        /* white noise      */
        int32_t n2 = (int32_t)(r & 0xFFFFu) - 32768;
        int32_t mix;

        /* a band: the noise less its low part (one pole), then two low
         * poles, so the hiss above the band falls away fast */
        f_lo += ((n1 - f_lo) * FILTER_A_LO) >> 15;
        f_hi += (((n1 - f_lo) - f_hi) * FILTER_A_HI) >> 15;
        f_hi2 += ((f_hi - f_hi2) * FILTER_A_HI) >> 15;
        s_lo += ((n2 - s_lo) * SWISH_A_LO) >> 15;
        s_hi += (((n2 - s_lo) - s_hi) * SWISH_A_HI) >> 15;
        s_hi2 += ((s_hi - s_hi2) * SWISH_A_HI) >> 15;
        f_acc += f_step;
        s_acc += s_step;
        mix = ((f_hi2 * (f_acc >> 8)) >> 15) + ((s_hi2 * (s_acc >> 8)) >> 15);

        for (int k = 0; k < SOUND_VOICES; k++) {
            Voice *v = &voices[k];
            if (!v->live)
                continue;

            mix += (int32_t)(((int32_t)sine_table[v->phase >> (32 - SOUND_SINE_BITS)] *
                              v->level) >> 15);
            v->phase += v->step;
            if (v->rise_left > 0) {
                v->step = (uint32_t)((int32_t)v->step + v->step_rise);
                v->rise_left--;
            }
            if (v->attack_left > 0) {
                v->level += v->attack_step;
                v->attack_left--;
                continue;
            }
            v->level = (v->level * v->decay) >> 15;     /* fits 32 bits */
            if (v->level < SOUND_END_LEVEL)
                v->live = 0;
        }

        if (mix > 32767)
            mix = 32767;
        if (mix < -32768)
            mix = -32768;
        chunk[i] = (int16_t)((mix * SOUND_GAIN) >> 15);       /* fits 32 bits */
    }
    filter_prev = f_end;
    swish_prev = s_end;
}

/* stop every sound and empty the queue, before a long wait */
void sound_hush(void)
{
    for (int i = 0; i < SOUND_VOICES; i++)
        voices[i].live = 0;
    for (int i = 0; i < SOUND_PENDING_MAX; i++)
        pending[i].delay = 0;
    preview_filter = preview_swish = 0;
    filter_prev = swish_prev = 0;
    if (sound_on)
        plat_sound_clear();
}

void sound_update(void)
{
    if (!sound_on)
        return;

    int want = SOUND_TARGET_FRAMES - plat_sound_queued();

    while (want >= SOUND_MIN_FILL) {
        int n = want < SOUND_CHUNK ? want : SOUND_CHUNK;
        make_chunk(n);
        plat_sound_write(chunk, n);
        want -= n;
    }
}
