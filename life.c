/*
 * life.c - life mode: happiness, the once-a-second life of the fish and the
 * snails, the notices it raises, the life box, and its state on the card.
 * See life.h.
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "dwellers.h"
#include "fish.h"
#include "life.h"
#include "platform.h"
#include "render.h"
#include "settings.h"

#define NOTICES_MAX   4
#define DRIFT_SECS   20     /* happiness moves one step this often      */

static int      happiness = LIFE_HAPPY_START;
static int      ticks, secs;
static char     notices[NOTICES_MAX][NOTICE_LEN];
static int      notice_head, notice_n;
static char     taken[NOTICE_LEN];
static int      shown_happy = -1, shown_fish = -1, shown_hungry = -1;
static int      was_on;

int life_on(void)
{
    return settings_count(ROW_LIFE) != 0;
}

int life_happiness(void)
{
    return happiness;
}

void life_mark(void)
{
    rd_dirty_rect(LIFEBOX_X, LIFEBOX_Y, LIFEBOX_W, LIFEBOX_H);
}

static void happy_add(int d)
{
    happiness += d;
    if (happiness < 0)
        happiness = 0;
    if (happiness > 100)
        happiness = 100;
}

void life_fed(void)
{
    if (life_on() && (secs & 3) == 0)
        happy_add(1);
}

void life_pinch(void)
{
    if (!life_on())
        return;
    /* food for hungry fish pleases them; heaps of it for full ones do not */
    if (fish_hunger_average() > 40)
        happy_add(LIFE_HAPPY_FEED);
    else
        happy_add(-1);
}

void life_notice(const char *text)
{
    if (notice_n == NOTICES_MAX) {          /* drop the oldest            */
        notice_head = (notice_head + 1) % NOTICES_MAX;
        notice_n--;
    }
    char *d = notices[(notice_head + notice_n) % NOTICES_MAX];

    strncpy(d, text, NOTICE_LEN - 1);
    d[NOTICE_LEN - 1] = 0;
    notice_n++;
}

const char *life_take_notice(void)
{
    if (!notice_n)
        return 0;
    memcpy(taken, notices[notice_head], NOTICE_LEN);
    notice_head = (notice_head + 1) % NOTICES_MAX;
    notice_n--;
    return taken;
}

void life_tick(void)
{
    int on = life_on();

    if (on != was_on) {
        was_on = on;
        life_mark();
    }
    if (!on)
        return;
    if (++ticks < TICKS_PER_SEC)
        return;
    ticks = 0;
    secs++;

    fish_life_second(happiness);
    dwellers_life_second();

    if (secs % DRIFT_SECS == 0) {
        /* happiness drifts to what the fish's hunger says it should be */
        int target = 100 - fish_hunger_average() * 100 / 255;

        if (fish_count_live() == 0)
            target = 0;
        if (happiness < target)
            happy_add(1);
        else if (happiness > target)
            happy_add(-1);
    }
    if (secs % (LIFE_SAVE_MINUTES * 60) == 0)
        life_save();

    int hungry = fish_hunger_average() >= LIFE_HUNGRY;

    if (happiness != shown_happy || fish_count_live() != shown_fish
        || hungry != shown_hungry)
        life_mark();
}

/* ---- the card ------------------------------------------------------- */
#define LIFE_BYTES  (5 + FISH_MAX * 4 + 1)

static uint8_t file_buf[LIFE_BYTES];

static uint8_t sum_of(const uint8_t *b, int n)
{
    uint8_t s = 0x5A;

    for (int i = 0; i < n; i++)
        s = (uint8_t)(s * 31 + b[i]);
    return s;
}

int life_save(void)
{
    int n = 0;

    file_buf[n++] = LIFE_MARK0;
    file_buf[n++] = LIFE_MARK1;
    file_buf[n++] = LIFE_VERSION;
    file_buf[n++] = (uint8_t)happiness;
    file_buf[n++] = (uint8_t)FISH_MAX;
    n += fish_life_pack(file_buf + n, LIFE_BYTES - n - 1);
    file_buf[n] = sum_of(file_buf, n);
    n++;
    plat_sound_clear();
    return plat_store_write(LIFE_FILE, file_buf, n);
}

int life_load(void)
{
    int n = plat_store_read(LIFE_FILE, file_buf, LIFE_BYTES);

    if (n < 6 || file_buf[0] != LIFE_MARK0 || file_buf[1] != LIFE_MARK1
        || file_buf[2] != LIFE_VERSION || file_buf[4] != (uint8_t)FISH_MAX
        || sum_of(file_buf, n - 1) != file_buf[n - 1])
        return 0;
    happiness = file_buf[3] > 100 ? 100 : file_buf[3];
    fish_life_unpack(file_buf + 5, n - 6);
    life_mark();
    return 1;
}

/* ---- the life box --------------------------------------------------- */
static void put_num(char *s, int *k, int v)
{
    char t[8];
    int  n = 0;

    if (v < 0)
        v = 0;
    do {
        t[n++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && n < 7);
    while (n)
        s[(*k)++] = t[--n];
}

static void put_str(char *s, int *k, const char *t)
{
    while (*t)
        s[(*k)++] = *t++;
}

void life_compose(Canvas *ui)
{
    if (!life_on())
        return;
    if (!cv_overlaps(ui, LIFEBOX_X, LIFEBOX_Y, LIFEBOX_X + LIFEBOX_W - 1,
                     LIFEBOX_Y + LIFEBOX_H - 1))
        return;

    char text[32];
    int  k = 0;
    int  hungry = fish_hunger_average() >= LIFE_HUNGRY;

    shown_happy = happiness;
    shown_fish = fish_count_live();
    shown_hungry = hungry;

    put_str(text, &k, "FISH ");
    put_num(text, &k, shown_fish);
    put_str(text, &k, hungry ? "  HUNGRY!" : "");
    text[k] = 0;

    uint16_t bar = happiness >= 60 ? COL_GREEN
                 : happiness >= 30 ? COL_YELLOW : COL_RED;

    cv_rect(ui, LIFEBOX_X, LIFEBOX_Y + 2, LIFEBOX_W, LIFEBOX_H - 4, COL_BLACK);
    cv_frame(ui, LIFEBOX_X, LIFEBOX_Y + 2, LIFEBOX_W, LIFEBOX_H - 4, COL_GREY);
    cv_text(ui, LIFEBOX_X + 4, LIFEBOX_Y + LIFEBOX_TEXT_Y, text, COL_WHITE);
    /* happiness: a small bar at the right */
    int bx = LIFEBOX_X + LIFEBOX_W - 44, by = LIFEBOX_Y + LIFEBOX_TEXT_Y + 2;

    cv_frame(ui, bx, by, 40, 6, COL_GREY);
    cv_rect(ui, bx + 1, by + 1, 38 * happiness / 100, 4, bar);
}
