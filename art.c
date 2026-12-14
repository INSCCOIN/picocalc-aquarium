/*
 * art.c - hand-made pixel art: the built-in pictures (art_const.h) and the
 * user's, read from OCEANART.TXT on the SD card.
 *
 * The file is plain text. A picture starts with its name in brackets, then
 * has colour lines (a key, '=', and red, green, blue from 0 to 255), then its
 * rows, all the same length, one character a pixel ('.' is nothing):
 *
 *     [CLOWNFISH]
 *     o=255,125,25
 *     k=25,20,20
 *     ..kkk..
 *     .koook.
 *     ..kkk..
 *
 * Lines that start with '#' are notes. A name that is not one of the
 * built-in pictures is skipped. The pictures face right.
 */
#include <string.h>

#include "art.h"
#include "art_const.h"
#include "platform.h"

static ArtPic   user_pic[ART_USER_MAX];
static int      user_n;
static char     user_text[ART_FILE_MAX + 1];  /* the file, cut up in place */
static char     user_keys[ART_USER_MAX][ART_PAL_MAX + 1];
static uint16_t user_cols[ART_USER_MAX][ART_PAL_MAX];
static const ArtPic *chosen[ART_COUNT];
static uint32_t generation = 1;

const ArtPic *art_get(int id)
{
    if (id < 0 || id >= ART_COUNT)
        return 0;
    return chosen[id] ? chosen[id] : &ART_BUILTIN[id];
}

int art_for_fish(int species, int puff_stage)
{
    switch (species) {
    case SP_CLOWN:     return ART_CLOWN;
    case SP_BTANG:     return ART_BTANG;
    case SP_YTANG:     return ART_YTANG;
    case SP_BUTTERFLY: return ART_BUTTERFLY;
    case SP_GRAMMA:    return ART_GRAMMA;
    case SP_MANDARIN:  return ART_MANDARIN;
    case SP_HAWK:      return ART_HAWK;
    case SP_WRASSE:    return ART_WRASSE;
    case SP_PUFFER:    return puff_stage >= PUFF_STAGES / 2 ? ART_PUFFER_BIG
                                                            : ART_PUFFER;
    default:           return -1;
    }
}

uint32_t art_generation(void)
{
    return generation;
}

/* ---- reading the file ------------------------------------------------ */
static int number(char **s)
{
    int v = 0;

    while (**s == ' ')
        (*s)++;
    while (**s >= '0' && **s <= '9')
        v = v * 10 + (*(*s)++ - '0');
    while (**s == ' ' || **s == ',')
        (*s)++;
    return v > 255 ? 255 : v;
}

static int builtin_named(const char *name)
{
    for (int i = 0; i < ART_COUNT; i++)
        if (strcmp(ART_BUILTIN[i].name, name) == 0)
            return i;
    return -1;
}

/* finish picture n: its rows run from rows to end, packed together */
static void finish(int n, int id, char *rows, int w, int h)
{
    ArtPic *a = &user_pic[n];

    if (id < 0 || w <= 0 || h <= 0 || w > 255 || h > 255
        || w > SPRITE_SCRATCH_W - 4 || h > SPRITE_SCRATCH_H - 4)
        return;
    a->name = ART_BUILTIN[id].name;
    a->w = (uint8_t)w;
    a->h = (uint8_t)h;
    a->data = rows;
    a->keys = user_keys[n];
    a->cols = user_cols[n];
    a->ncols = (uint8_t)strlen(user_keys[n]);
    chosen[id] = a;
}

int art_load_user(void)
{
    int len = plat_store_read(ART_FILE, user_text, ART_FILE_MAX);
    int loaded = 0;

    memset(chosen, 0, sizeof chosen);
    user_n = 0;
    generation++;
    if (len <= 0)
        return 0;
    user_text[len] = 0;

    char *p = user_text;
    int   id = -1, w = 0, h = 0, n = -1;
    char *rows = 0, *put = 0;

    while (*p) {
        char *line = p;
        char *end = line;

        while (*end && *end != '\n')
            end++;
        p = *end ? end + 1 : end;
        while (end > line && (end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t'))
            end--;
        *end = 0;
        if (!*line || *line == '#')
            continue;

        if (*line == '[') {
            if (n >= 0 && rows) {
                finish(n, id, rows, w, h);
                loaded += chosen[id] == &user_pic[n];
            }
            char *close = strchr(line, ']');

            if (close)
                *close = 0;
            id = builtin_named(line + 1);
            n = (id >= 0 && user_n < ART_USER_MAX) ? user_n++ : -1;
            if (n >= 0)
                user_keys[n][0] = 0;
            w = h = 0;
            rows = put = 0;
            continue;
        }
        if (n < 0)
            continue;
        if (line[1] == '=' && line[0] != '.' && !rows) {
            int k = (int)strlen(user_keys[n]);

            if (k < ART_PAL_MAX) {
                char *s = line + 2;
                int r = number(&s), g = number(&s), b = number(&s);

                user_keys[n][k] = line[0];
                user_keys[n][k + 1] = 0;
                user_cols[n][k] = PIX(r, g, b);
            }
            continue;
        }
        /* a row: packed down over the text already read */
        int lw = (int)(end - line);

        if (!rows) {
            rows = put = line;
            w = lw;
        }
        if (lw != w)
            continue;                       /* a row of the wrong length  */
        memmove(put, line, (size_t)lw);
        put += lw;
        h++;
    }
    if (n >= 0 && rows) {
        finish(n, id, rows, w, h);
        loaded += chosen[id] == &user_pic[n];
    }
    return loaded;
}

/* ---- drawing -------------------------------------------------------- */
void art_draw(Canvas *c, const ArtPic *a, int cx, int cy, int f, int pct)
{
    if (!a)
        return;
    if (pct < 10)
        pct = 10;
    int dw = a->w * pct / 100, dh = a->h * pct / 100;

    if (dw < 1)
        dw = 1;
    if (dh < 1)
        dh = 1;
    int x0 = cx - dw / 2, y0 = cy - dh / 2;

    if (!cv_overlaps(c, x0, y0, x0 + dw - 1, y0 + dh - 1))
        return;
    for (int dy = 0; dy < dh; dy++) {
        int sy = dy * a->h / dh;
        const char *row = a->data + sy * a->w;

        for (int dx = 0; dx < dw; dx++) {
            int  sx = dx * a->w / dw;
            char k = row[f < 0 ? a->w - 1 - sx : sx];

            if (k == '.' || k == ' ')
                continue;
            const char *hit = memchr(a->keys, k, a->ncols);

            if (hit)
                cv_pixel(c, x0 + dx, y0 + dy, a->cols[hit - a->keys]);
        }
    }
}
