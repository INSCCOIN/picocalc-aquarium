/*
 * layout.c - the sea floor layout (see layout.h). Portable C.
 *
 * File: mark 'O', mark 'Y', version, number of items, then four bytes an
 * item (kind, variant + 16 * layer, x low byte, x high byte), then a check
 * byte (the sum of all the bytes before it).
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "layout.h"
#include "platform.h"
#include "settings.h"
#include "world.h"

static LayoutDef items[LAYOUT_MAX];
static uint8_t   rank[LAYOUT_MAX];      /* its number among its kind      */
static int       n_items;
static uint32_t  generation = 1;

#define HEADER_BYTES 4
#define FILE_MAX     (HEADER_BYTES + LAYOUT_MAX * 4 + 1)

static void renumber(void)
{
    int seen[LAYOUT_KINDS] = { 0 };

    for (int i = 0; i < n_items; i++)
        rank[i] = (uint8_t)seen[items[i].kind]++;
    generation++;
}

void layout_refresh(void)
{
    generation++;
}

/* the starting layout: the deep items first (so they are among the shown
 * ones), then the reef, squeezed so that none of it stands in the trench */
void layout_defaults(void)
{
    const int margin = 36;
    const int avail = WORLD_W - TRENCH_W - 2 * margin;

    n_items = 0;
    for (int i = 0; i < DEEP_LAYOUT_N && n_items < LAYOUT_MAX; i++)
        items[n_items++] = DEEP_LAYOUT[i];
    for (int i = 0; i < DEFAULT_LAYOUT_N && n_items < LAYOUT_MAX; i++) {
        LayoutDef it = DEFAULT_LAYOUT[i];
        int x = it.x * avail / WORLD_W;

        if (x >= TRENCH_X0 - margin)
            x += TRENCH_W + 2 * margin;
        it.x = (int16_t)wrap_x(x);
        items[n_items++] = it;
    }
    renumber();
}

int layout_count(void)
{
    return n_items;
}

const LayoutDef *layout_item(int i)
{
    return &items[i];
}

int layout_shown(int i)
{
    if (i < 0 || i >= n_items)
        return 0;
    return rank[i] < settings_count(LAYOUT_ROW[items[i].kind]);
}

int layout_kind_total(int kind)
{
    int n = 0;

    for (int i = 0; i < n_items; i++)
        n += items[i].kind == kind;
    return n;
}

uint32_t layout_generation(void)
{
    return generation;
}

int layout_add(int kind, int x)
{
    int total = layout_kind_total(kind);
    int shown = settings_count(LAYOUT_ROW[kind]);

    if (shown < total) {
        /* one of the kind is in the list but not shown: bring it here.
         * Items are shown in list order, so it is moved to just after the
         * last shown one of its kind. */
        int last = -1, hidden = -1;

        for (int i = 0; i < n_items; i++)
            if (items[i].kind == kind) {
                if (rank[i] < shown)
                    last = i;
                else if (hidden < 0)
                    hidden = i;
            }
        LayoutDef it = items[hidden];

        it.x = (int16_t)wrap_x(x);
        memmove(&items[hidden], &items[hidden + 1],
                (size_t)(n_items - hidden - 1) * sizeof items[0]);
        int at = last < hidden ? last + 1 : last;   /* after the removal  */

        if (last < 0)
            at = 0;
        memmove(&items[at + 1], &items[at], (size_t)(n_items - 1 - at) * sizeof items[0]);
        items[at] = it;
        renumber();
        settings_set_count(LAYOUT_ROW[kind], shown + 1);
        return 1;
    }
    if (total >= LAYOUT_KIND_MAX[kind] || n_items >= LAYOUT_MAX)
        return 0;
    items[n_items].kind = (uint8_t)kind;
    items[n_items].variant = (uint8_t)(total % LAYOUT_VARIANTS);
    items[n_items].layer = (uint8_t)((kind == LK_ANEMONE || kind == LK_SEAGRASS)
                                     ? LAYER_FRONT : (total & 1 && kind == LK_KELP));
    items[n_items].x = (int16_t)wrap_x(x);
    n_items++;
    renumber();
    settings_set_count(LAYOUT_ROW[kind], total + 1);
    return 1;
}

int layout_nearest(int x, int radius)
{
    int best = -1, best_d = radius + 1;

    for (int i = 0; i < n_items; i++) {
        if (!layout_shown(i))
            continue;
        int d = wrap_dx(x, items[i].x);

        d = d < 0 ? -d : d;
        if (d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

int layout_remove(int i)
{
    if (i < 0 || i >= n_items)
        return 0;
    int kind = items[i].kind;
    int was_shown = layout_shown(i);

    memmove(&items[i], &items[i + 1], (size_t)(n_items - i - 1) * sizeof items[0]);
    n_items--;
    renumber();
    int total = layout_kind_total(kind);
    int row = LAYOUT_ROW[kind];
    if (was_shown && settings_count(row) > 0)
        settings_set_count(row, settings_count(row) - 1);
    if (settings_count(row) > total)
        settings_set_count(row, total);
    return 1;
}

int layout_save(void)
{
    uint8_t buf[FILE_MAX];
    int n = 0;
    uint8_t sum = 0;

    buf[n++] = LAYOUT_MARK0;
    buf[n++] = LAYOUT_MARK1;
    buf[n++] = LAYOUT_VERSION;
    buf[n++] = (uint8_t)n_items;
    for (int i = 0; i < n_items; i++) {
        buf[n++] = items[i].kind;
        buf[n++] = (uint8_t)(items[i].variant | (items[i].layer << 4));
        buf[n++] = (uint8_t)(items[i].x & 255);
        buf[n++] = (uint8_t)((items[i].x >> 8) & 255);
    }
    for (int i = 0; i < n; i++)
        sum = (uint8_t)(sum + buf[i]);
    buf[n++] = sum;
    return plat_store_write(LAYOUT_FILE, buf, n);
}

int layout_load(void)
{
    uint8_t buf[FILE_MAX];
    int len = plat_store_read(LAYOUT_FILE, buf, (int)sizeof buf);
    uint8_t sum = 0;

    if (len < HEADER_BYTES + 1 || buf[0] != LAYOUT_MARK0 ||
        buf[1] != LAYOUT_MARK1 || buf[2] != LAYOUT_VERSION)
        return 0;
    int n = buf[3];
    if (n > LAYOUT_MAX || len != HEADER_BYTES + n * 4 + 1)
        return 0;
    for (int i = 0; i < len - 1; i++)
        sum = (uint8_t)(sum + buf[i]);
    if (sum != buf[len - 1])
        return 0;

    int kept = 0, per_kind[LAYOUT_KINDS] = { 0 };
    for (int i = 0; i < n; i++) {
        const uint8_t *p = &buf[HEADER_BYTES + i * 4];
        int kind = p[0];

        if (kind >= LAYOUT_KINDS || per_kind[kind] >= LAYOUT_KIND_MAX[kind])
            continue;
        per_kind[kind]++;
        items[kept].kind = (uint8_t)kind;
        items[kept].variant = (uint8_t)(p[1] & 3);
        items[kept].layer = (uint8_t)((p[1] >> 4) & 1);
        items[kept].x = (int16_t)wrap_x(p[2] | (p[3] << 8));
        kept++;
    }
    n_items = kept;
    renumber();
    return 1;
}
