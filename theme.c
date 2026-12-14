/*
 * theme.c - themes (see theme.h). Portable C, integer only.
 *
 * OCEANTHM.TXT holds sections like this; lines starting # are notes:
 *
 *   [MY LAGOON]
 *   WATER TOP=90,225,230
 *   WATER BOTTOM=20,140,180
 *   WATER DEEP=8,40,80
 *   SAND=245,235,205
 *   SAND DARK=220,205,170
 *   ROCK=150,140,125
 *   SKY=140,215,255
 *   KELP=10
 *
 * A colour left out keeps the OCEAN theme's. Any other NAME=number line sets
 * the setting of that name (as the panels show it) when the theme is chosen.
 */
#include <stdint.h>
#include <string.h>

#include "aquarium_const.h"
#include "fixmath.h"
#include "platform.h"
#include "settings.h"
#include "theme.h"

enum { TC_WTOP, TC_WBOT, TC_WDEEP, TC_SAND, TC_SANDLO, TC_ROCK, TC_SKY, TC_COUNT };
static const char *const TC_KEY[TC_COUNT] = {
    "WATER TOP", "WATER BOTTOM", "WATER DEEP", "SAND", "SAND DARK", "ROCK", "SKY"
};

typedef struct {
    char    name[THEME_NAME_MAX + 1];
    uint8_t col[TC_COUNT][3];
    uint8_t nset;
    uint8_t set_row[THEME_SETS_MAX];
    uint8_t set_val[THEME_SETS_MAX];
} Theme;

static const Theme BUILTIN[THEMES_BUILTIN] = {
    { "OCEAN", { { 80, 200, 235 }, { 20, 85, 165 }, { 6, 24, 70 },
                 { 224, 200, 150 }, { 196, 170, 120 }, { 120, 105, 90 },
                 { 150, 210, 250 } }, 0, { 0 }, { 0 } },
    { "TROPICAL", { { 90, 230, 225 }, { 20, 145, 185 }, { 8, 40, 85 },
                    { 248, 240, 212 }, { 222, 210, 176 }, { 160, 148, 130 },
                    { 135, 215, 255 } }, 0, { 0 }, { 0 } },
    { "KELP FOREST", { { 80, 175, 155 }, { 22, 82, 92 }, { 6, 26, 40 },
                       { 176, 156, 116 }, { 136, 116, 84 }, { 96, 92, 82 },
                       { 175, 205, 215 } }, 2, { ROW_KELP, ROW_SEAGRASS },
                       { KELP_MAX, SEAGRASS_MAX } },
    { "ARCTIC", { { 160, 205, 225 }, { 42, 84, 124 }, { 10, 20, 46 },
                  { 196, 200, 206 }, { 150, 156, 166 }, { 112, 116, 126 },
                  { 205, 218, 232 } }, 0, { 0 }, { 0 } },
    { "TWILIGHT", { { 125, 140, 225 }, { 44, 42, 135 }, { 14, 10, 52 },
                    { 206, 184, 172 }, { 162, 140, 142 }, { 112, 96, 112 },
                    { 205, 160, 222 } }, 0, { 0 }, { 0 } }
};

static Theme    user[THEMES_MAX - THEMES_BUILTIN];
static int      user_n;
static int      applied = -1;
static int      ready;
static uint32_t generation;
static Theme    cur;
static uint16_t sand_col[SAND_COL_COUNT];
static uint16_t rock_col[4];
static uint16_t sky_col;
static char     text[THEME_FILE_MAX + 1];

int theme_count(void)
{
    return THEMES_BUILTIN + user_n;
}

static const Theme *get(int i)
{
    if (i >= 0 && i < THEMES_BUILTIN)
        return &BUILTIN[i];
    if (i >= THEMES_BUILTIN && i < THEMES_BUILTIN + user_n)
        return &user[i - THEMES_BUILTIN];
    return 0;
}

const char *theme_name(int i)
{
    const Theme *t = get(i);

    return t ? t->name : "-";
}

static uint16_t pix(const uint8_t *c, int f)      /* f/256 brighter or dimmer */
{
    return PIX(clamp(c[0] * f / 256, 0, 255), clamp(c[1] * f / 256, 0, 255),
               clamp(c[2] * f / 256, 0, 255));
}

static uint16_t towards_white(const uint8_t *c, int t)
{
    return PIX(c[0] + (255 - c[0]) * t / 256, c[1] + (255 - c[1]) * t / 256,
               c[2] + (255 - c[2]) * t / 256);
}

static void make_colours(void)
{
    /* the sand: mostly its colour, some lighter, a darker grain, a glint */
    for (int i = 0; i < 4; i++)
        sand_col[i] = pix(cur.col[TC_SAND], 256);
    sand_col[4] = sand_col[5] = pix(cur.col[TC_SAND], 276);
    sand_col[6] = pix(cur.col[TC_SANDLO], 256);
    sand_col[7] = towards_white(cur.col[TC_SAND], 100);
    rock_col[0] = pix(cur.col[TC_ROCK], 256);
    rock_col[1] = pix(cur.col[TC_ROCK], 224);
    rock_col[2] = pix(cur.col[TC_ROCK], 288);
    rock_col[3] = pix(cur.col[TC_ROCK], 202);
    sky_col = pix(cur.col[TC_SKY], 256);
}

int theme_apply(void)
{
    int i = settings_count(ROW_THEME);
    const Theme *t = get(i);

    if (!t)
        t = &BUILTIN[0];
    if (i == applied && memcmp(&cur, t, sizeof cur) == 0)
        return 0;
    int first = applied < 0;

    cur = *t;
    applied = i;
    ready = 1;
    generation++;
    make_colours();
    if (!first)                         /* not at start: the saved counts win */
        for (int k = 0; k < t->nset; k++)
            settings_set_count(t->set_row[k], t->set_val[k]);
    return 1;
}

static void ensure(void)
{
    if (!ready) {
        cur = BUILTIN[0];
        make_colours();
        ready = 1;
    }
}

uint32_t theme_generation(void)
{
    return generation;
}

void theme_water(int which, int *r, int *g, int *b)
{
    const uint8_t *c = cur.col[TC_WTOP + clamp(which, 0, 2)];

    ensure();
    c = cur.col[TC_WTOP + clamp(which, 0, 2)];
    *r = c[0];
    *g = c[1];
    *b = c[2];
}

uint16_t theme_sand(int i)
{
    ensure();
    return sand_col[i & (SAND_COL_COUNT - 1)];
}

uint16_t theme_rock(int i)
{
    ensure();
    return rock_col[i & 3];
}

uint16_t theme_sky(void)
{
    ensure();
    return sky_col;
}

/* ---- reading OCEANTHM.TXT ------------------------------------------- */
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

static void upper(char *s)
{
    for (; *s; s++)
        if (*s >= 'a' && *s <= 'z')
            *s = (char)(*s - 'a' + 'A');
}

static void one_line(Theme *t, char *line)
{
    char *eq = strchr(line, '=');

    if (!eq)
        return;
    char *ke = eq;

    while (ke > line && ke[-1] == ' ')
        ke--;
    *ke = 0;
    upper(line);
    char *v = eq + 1;

    for (int k = 0; k < TC_COUNT; k++)
        if (strcmp(line, TC_KEY[k]) == 0) {
            t->col[k][0] = (uint8_t)number(&v);
            t->col[k][1] = (uint8_t)number(&v);
            t->col[k][2] = (uint8_t)number(&v);
            return;
        }
    for (int r = 0; r < ROW_COUNT; r++)
        if (SETTING_ROWS[r].count_max && strcmp(line, SETTING_ROWS[r].label) == 0 &&
            t->nset < THEME_SETS_MAX && r != ROW_THEME) {
            int n = number(&v);

            t->set_row[t->nset] = (uint8_t)r;
            t->set_val[t->nset] = (uint8_t)(n > SETTING_ROWS[r].count_max
                                            ? SETTING_ROWS[r].count_max : n);
            t->nset++;
            return;
        }
}

int theme_load_user(void)
{
    int len = plat_store_read(THEME_FILE, text, THEME_FILE_MAX);
    Theme *t = 0;

    user_n = 0;
    if (len <= 0)
        return 0;
    text[len] = 0;

    char *p = text;

    while (*p) {
        char *line = p, *end = line;

        while (*end && *end != '\n')
            end++;
        p = *end ? end + 1 : end;
        while (end > line && (end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t'))
            end--;
        *end = 0;
        while (*line == ' ' || *line == '\t')
            line++;
        if (!*line || *line == '#')
            continue;
        if (*line == '[') {
            char *close = strchr(line, ']');
            int dup = 0;

            if (close)
                *close = 0;
            upper(line + 1);
            for (int i = 0; i < THEMES_BUILTIN; i++)
                dup |= strcmp(BUILTIN[i].name, line + 1) == 0;
            t = 0;
            if (dup || user_n >= THEMES_MAX - THEMES_BUILTIN)
                continue;                   /* the built-ins stay as they are */
            t = &user[user_n++];
            *t = BUILTIN[0];
            t->nset = 0;
            strncpy(t->name, line + 1, THEME_NAME_MAX);
            t->name[THEME_NAME_MAX] = 0;
            continue;
        }
        if (t)
            one_line(t, line);
    }
    applied = applied < 0 ? -1 : THEMES_MAX;   /* look again at the next apply */
    return user_n;
}

/* ---- writing it ----------------------------------------------------- */
static int put(char *buf, int n, const char *s)
{
    while (*s && n < THEME_FILE_MAX)
        buf[n++] = *s++;
    return n;
}

static int put_num(char *buf, int n, int v)
{
    char d[4];
    int k = 0;

    do {
        d[k++] = (char)('0' + v % 10);
        v /= 10;
    } while (v && k < 3);
    while (k && n < THEME_FILE_MAX)
        buf[n++] = d[--k];
    return n;
}

int theme_save(void)
{
    int n = 0;

    n = put(text, n, "# PicoCalc Ocean themes. Change these, or add your own\n"
                     "# [SECTIONS] (up to " );
    n = put_num(text, n, THEMES_MAX - THEMES_BUILTIN);
    n = put(text, n, " of your own; the built-in names are kept as\n"
                     "# they are). Colours are red,green,blue 0-255; NAME=number\n"
                     "# sets a setting, as the panels name it, when chosen.\n");
    for (int i = 0; i < theme_count(); i++) {
        const Theme *t = get(i);

        n = put(text, n, "\n[");
        n = put(text, n, t->name);
        n = put(text, n, "]\n");
        for (int k = 0; k < TC_COUNT; k++) {
            n = put(text, n, TC_KEY[k]);
            n = put(text, n, "=");
            for (int c = 0; c < 3; c++) {
                n = put_num(text, n, t->col[k][c]);
                n = put(text, n, c < 2 ? "," : "\n");
            }
        }
        for (int k = 0; k < t->nset; k++) {
            n = put(text, n, SETTING_ROWS[t->set_row[k]].label);
            n = put(text, n, "=");
            n = put_num(text, n, t->set_val[k]);
            n = put(text, n, "\n");
        }
    }
    return plat_store_write(THEME_FILE, text, n);
}
