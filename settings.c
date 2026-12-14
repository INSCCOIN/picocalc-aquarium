/*
 * settings.c - the user's settings and their file (see settings.h). Portable
 * C: the file is reached only through plat_store_read() and plat_store_write().
 *
 * File layout, one byte each: mark 'O', mark 'C', version, number of rows,
 * then for every row its count and its detail, then a check byte (the sum of
 * all the bytes before it). A file with another number of rows still loads:
 * rows it lacks keep their defaults, extra ones are ignored.
 *
 * Author: Thomas Dzubin
 */
#include <stdint.h>
#include <string.h>

#include "platform.h"
#include "aquarium_const.h"
#include "settings.h"

static uint8_t count_val[ROW_COUNT];
static uint8_t detail_val[ROW_COUNT];

#define HEADER_BYTES 4

/* the file must fit the buffers; this fails to compile if it does not */
typedef char settings_file_fits[(HEADER_BYTES + ROW_COUNT * 2 + 1 <=
                                 SETTINGS_FILE_MAX) ? 1 : -1];

void settings_defaults(void)
{
    for (int i = 0; i < ROW_COUNT; i++) {
        count_val[i] = SETTING_ROWS[i].count_def;
        detail_val[i] = SETTING_ROWS[i].detail_def;
    }
}

int settings_count(int row)
{
    return count_val[row];
}

void settings_set_count(int row, int v)
{
    const SettingRow *r = &SETTING_ROWS[row];

    if (v < 0)
        v = 0;
    if (v > r->count_max)
        v = r->count_max;
    count_val[row] = (uint8_t)v;
}

int settings_detail(int row)
{
    return detail_val[row];
}

static uint8_t count_kept[ROW_COUNT];
static uint8_t detail_kept[ROW_COUNT];

void settings_remember(void)
{
    memcpy(count_kept, count_val, sizeof count_val);
    memcpy(detail_kept, detail_val, sizeof detail_val);
}

int settings_revert(void)
{
    int changed = memcmp(count_kept, count_val, sizeof count_val) != 0 ||
                  memcmp(detail_kept, detail_val, sizeof detail_val) != 0;

    memcpy(count_val, count_kept, sizeof count_val);
    memcpy(detail_val, detail_kept, sizeof detail_val);
    return changed;
}

int settings_has_field(int row, int field)
{
    return field == FIELD_COUNT ? SETTING_ROWS[row].count_max != 0
                                : SETTING_ROWS[row].detail_max != 0;
}

int settings_adjust(int row, int field, int dir)
{
    const SettingRow *r = &SETTING_ROWS[row];
    int v, lo, hi, step;

    if (!settings_has_field(row, field))
        return 0;
    if (field == FIELD_COUNT) {
        v = count_val[row]; lo = 0; hi = r->count_max; step = r->count_step;
    } else {
        v = detail_val[row]; lo = 1; hi = r->detail_max; step = 1;
    }

    int nv = v + dir * step;
    if (nv < lo)
        nv = lo;
    if (nv > hi)
        nv = hi;
    if (nv == v)
        return 0;

    if (field == FIELD_COUNT)
        count_val[row] = (uint8_t)nv;
    else
        detail_val[row] = (uint8_t)nv;
    return 1;
}

/* ===================================================================== */
/*  The file                                                              */
/* ===================================================================== */
static int build_file(uint8_t *buf)
{
    int n = 0;

    buf[n++] = SETTINGS_MARK0;
    buf[n++] = SETTINGS_MARK1;
    buf[n++] = SETTINGS_VERSION;
    buf[n++] = ROW_COUNT;
    for (int i = 0; i < ROW_COUNT; i++) {
        buf[n++] = count_val[i];
        buf[n++] = detail_val[i];
    }

    uint8_t sum = 0;
    for (int i = 0; i < n; i++)
        sum = (uint8_t)(sum + buf[i]);
    buf[n++] = sum;
    return n;
}

static int in_range(int row, int field, int v)
{
    const SettingRow *r = &SETTING_ROWS[row];

    if (field == FIELD_COUNT)
        return v >= 0 && v <= r->count_max;
    return r->detail_max == 0 ? v == 0 : (v >= 1 && v <= r->detail_max);
}

int settings_load_ok(void)
{
    uint8_t buf[SETTINGS_FILE_MAX];
    int len = plat_store_read(SETTINGS_FILE, buf, (int)sizeof buf);

    if (len < HEADER_BYTES + 1)
        return 0;                       /* no file: the defaults stand    */
    if (buf[0] != SETTINGS_MARK0 || buf[1] != SETTINGS_MARK1 ||
        buf[2] != SETTINGS_VERSION)
        return 0;

    int rows = buf[3];
    if (len != HEADER_BYTES + rows * 2 + 1)
        return 0;

    uint8_t sum = 0;
    for (int i = 0; i < len - 1; i++)
        sum = (uint8_t)(sum + buf[i]);
    if (sum != buf[len - 1])
        return 0;

    for (int i = 0; i < rows && i < ROW_COUNT; i++) {
        int c = buf[HEADER_BYTES + i * 2];
        int d = buf[HEADER_BYTES + i * 2 + 1];
        if (in_range(i, FIELD_COUNT, c))
            count_val[i] = (uint8_t)c;
        if (in_range(i, FIELD_DETAIL, d))
            detail_val[i] = (uint8_t)d;
    }
    return 1;
}

void settings_load(void)
{
    settings_load_ok();
}

int settings_save(void)
{
    uint8_t buf[SETTINGS_FILE_MAX], back[SETTINGS_FILE_MAX];
    int n = build_file(buf);

    for (int t = 0; t < SETTINGS_SAVE_TRIES; t++) {
        if (!plat_store_write(SETTINGS_FILE, buf, n))
            continue;
        int got = plat_store_read(SETTINGS_FILE, back, (int)sizeof back);
        if (got == n && memcmp(buf, back, (size_t)n) == 0)
            return 1;                   /* written and read back          */
    }
    return 0;
}
