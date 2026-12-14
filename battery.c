/*
 * battery.c - the battery indicator, see battery.h. Portable C: the level
 * comes from plat_battery(), the drawing is on the canvas like everything else.
 *
 * Green fill; yellow when low, red when nearly empty; cyan with a "+" while
 * charging. With no reading yet (or on a computer) the percentage shows "--".
 *
 * Author: Thomas Dzubin
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "aquarium_const.h"
#include "battery.h"
#include "platform.h"
#include "render.h"
#include "settings.h"
#include "sound.h"

static bool     started, known, charging, was_on = true;
static int      percent, failures;
static uint32_t next_read;

static void mark(void)
{
    rd_dirty_rect(BATT_X, BATT_Y, BATT_W, BATT_H);
}

void battery_service(uint32_t now_ms)
{
    bool on = settings_count(ROW_BATTERY) != 0;
    int new_percent;
    bool new_charging;

    if (on != was_on) {
        was_on = on;
        mark();
    }
    if (!on && settings_count(ROW_POWER) != POWER_AUTO)
        return;                             /* AUTO power needs the readings */
    if (!started) {                         /* the first read waits a moment */
        started = true;
        next_read = now_ms + BATT_FIRST_MS;
    }
    if ((int32_t)(now_ms - next_read) < 0 || failures >= BATT_MAX_FAILURES)
        return;

    next_read = now_ms + BATT_READ_MS;
    if (!plat_battery(&new_percent, &new_charging)) {
        failures++;
        sound_hush();                       /* a failed read can take a while */
        return;
    }
    failures = 0;
    if (on && (!known || new_percent != percent || new_charging != charging))
        mark();
    known = true;
    percent = new_percent;
    charging = new_charging;
}

int battery_on_battery(void)
{
    return known && !charging;
}

void battery_compose(Canvas *c)
{
    uint16_t fill_col = COL_GREEN, text_col = COL_WHITE;
    char text[BATT_TEXT_SIZE];
    int fill = 0;

    if (settings_count(ROW_BATTERY) == 0)
        return;

    if (known) {
        fill = (percent * BATT_FILL_W + BATT_FULL_PERCENT / 2) / BATT_FULL_PERCENT;
        if (fill == 0 && percent > 0)
            fill = 1;
        if (charging) {
            fill_col = COL_CYAN;
        } else if (percent <= BATT_LOW_PERCENT) {
            fill_col = percent <= BATT_EMPTY_PERCENT ? COL_RED : COL_YELLOW;
            text_col = COL_YELLOW;
        }
        snprintf(text, sizeof text, "%3d%%", percent);
    } else {
        snprintf(text, sizeof text, " --%%");
    }

    cv_rect(c, BATT_X, BATT_Y, BATT_W, BATT_H, COL_BLACK);
    /* the outline: a white box with its inside blanked, and the knob */
    cv_rect(c, BATT_ICON_X, BATT_ICON_Y, BATT_BODY_W, BATT_BODY_H, COL_WHITE);
    cv_rect(c, BATT_ICON_X + 1, BATT_ICON_Y + 1, BATT_BODY_W - 2,
            BATT_BODY_H - 2, COL_BLACK);
    cv_rect(c, BATT_ICON_X + BATT_BODY_W, BATT_ICON_Y + BATT_KNOB_Y,
            BATT_KNOB_W, BATT_KNOB_H, COL_WHITE);
    if (fill > 0)
        cv_rect(c, BATT_ICON_X + 2, BATT_ICON_Y + 2, fill, BATT_FILL_H,
                fill_col);
    if (known && charging)
        cv_text(c, BATT_MARK_X, BATT_TEXT_Y, "+", COL_CYAN);
    cv_text(c, BATT_TEXT_X, BATT_TEXT_Y, text, text_col);
}
