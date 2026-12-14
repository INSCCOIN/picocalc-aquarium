/*
 * panel.c - the settings panel (see panel.h). Portable C.
 *
 * Author: Thomas Dzubin
 */
#include <stdio.h>
#include <string.h>

#include "platform.h"
#include "aquarium_const.h"
#include "render.h"
#include "settings.h"
#include "theme.h"
#include "panel.h"

static int is_open;
static int page;                        /* PAGE_...                         */
static int sel;                         /* chosen row, counted in the page  */
static int top;                         /* first row shown, counted likewise */
static int sel_field = FIELD_COUNT;

/* rows shown at once: a longer page scrolls */
static int shown_rows(int pg)
{
    int n = PANEL_PAGE_TAB[pg].rows;

    return n < PANEL_ROWS_MAX ? n : PANEL_ROWS_MAX;
}

static int page_height(int pg)
{
    return SPANEL_HEAD + shown_rows(pg) * SPANEL_ROW_PITCH +
           PANEL_PAGE_TAB[pg].help_count * PANEL_HELP_PITCH + SPANEL_FOOT;
}

/* scroll so that the chosen row is in view */
static void keep_in_view(void)
{
    int n = shown_rows(page);

    if (sel < top)
        top = sel;
    if (sel >= top + n)
        top = sel - n + 1;
}

/* the row of SETTING_ROWS that is chosen */
static int sel_row(void)
{
    return PANEL_PAGE_TAB[page].first_row + sel;
}

/* whatever the panel might cover (pages differ in height) */
static void dirty_panel(void)
{
    rd_dirty_rect(SPANEL_X, SPANEL_Y, SPANEL_W, SPANEL_H_MAX);
}

/* keep the chosen field on one the chosen row really has */
static void fix_field(void)
{
    if (!settings_has_field(sel_row(), sel_field))
        sel_field = (sel_field == FIELD_COUNT) ? FIELD_DETAIL : FIELD_COUNT;
}

int panel_page_for_key(int code)
{
    for (int p = 0; p < PANEL_PAGES; p++)
        if (PANEL_PAGE_TAB[p].key == code)
            return p;
    return -1;
}

void panel_open(int pg)
{
    is_open = 1;
    page = pg;
    sel = 0;
    top = 0;
    settings_remember();                /* for Esc, which drops the changes */
    fix_field();
    dirty_panel();
}

int panel_is_open(void)
{
    return is_open;
}

int panel_row(void)
{
    return sel_row();
}

int panel_key(int code)
{
    int result = PANEL_NONE;
    int rows = PANEL_PAGE_TAB[page].rows;
    int to = panel_page_for_key(code);

    if (to >= 0) {
        if (to == page) {               /* the key that opened it: keep live */
            is_open = 0;
            result = PANEL_LIVE;
        } else {                        /* the other page, same session      */
            page = to;
            sel = 0;
            top = 0;
            fix_field();
        }
        dirty_panel();
        return result;
    }

    switch (code) {
    case PK_UP:
        sel = (sel + rows - 1) % rows;
        keep_in_view();
        fix_field();
        break;
    case PK_DOWN:
        sel = (sel + 1) % rows;
        keep_in_view();
        fix_field();
        break;
    case PK_LEFT:
    case PK_RIGHT:
        if (settings_adjust(sel_row(), sel_field, code == PK_RIGHT ? 1 : -1))
            result = PANEL_CHANGED;
        break;
    case PK_TAB: {
        int other = (sel_field == FIELD_COUNT) ? FIELD_DETAIL : FIELD_COUNT;
        if (settings_has_field(sel_row(), other))
            sel_field = other;
        break;
    }
    case ' ':
        if (page != PAGE_SOUND)
            return PANEL_NONE;
        return PANEL_TEST;              /* nothing on the panel changes    */
    case PK_ENTER:
        is_open = 0;
        result = PANEL_SAVE;
        break;
    case PK_ESC:
        is_open = 0;
        result = PANEL_CANCEL;
        break;
    default:
        return PANEL_NONE;
    }
    dirty_panel();
    return result;
}

/* a value, in a box of its own colours when it is the field being changed */
static void draw_value(Canvas *c, int x, int y, const char *s, int chosen)
{
    if (chosen) {
        cv_rect(c, x - 2, y - 1, (int)strlen(s) * GLYPH_W + 4, GLYPH_H + 1,
                COL_FIELD_ON_BG);
        cv_text(c, x, y, s, COL_FIELD_ON_FG);
    } else {
        cv_text(c, x, y, s, COL_GREEN);
    }
}

static void draw_centred_line(Canvas *c, int y, const char *s, uint16_t col)
{
    cv_text(c, SPANEL_X + (SPANEL_W - (int)strlen(s) * GLYPH_W) / 2, y, s, col);
}

void panel_compose(Canvas *c)
{
    const PanelPage *pg = &PANEL_PAGE_TAB[page];
    int h = page_height(page);
    char text[12];

    if (!is_open)
        return;
    if (!cv_overlaps(c, SPANEL_X, SPANEL_Y, SPANEL_X + SPANEL_W - 1,
                     SPANEL_Y + h - 1))
        return;

    cv_rect(c, SPANEL_X, SPANEL_Y, SPANEL_W, h, PANEL_FILL);
    cv_frame(c, SPANEL_X, SPANEL_Y, SPANEL_W, h, PANEL_BORDER);
    draw_centred_line(c, SPANEL_TITLE_Y, pg->title, COL_CYAN);

    for (int k = top; k < top + shown_rows(page); k++) {
        int i = pg->first_row + k;
        const SettingRow *r = &SETTING_ROWS[i];
        int y = SPANEL_ROW_Y0 + (k - top) * SPANEL_ROW_PITCH;

        cv_text(c, SPANEL_LABEL_X, y, r->label, k == sel ? COL_CYAN : COL_WHITE);

        if (r->count_max) {
            if (r->show == SHOW_NAMES && r->names)
                snprintf(text, sizeof text, "%s", r->names[settings_count(i)]);
            else if (r->show == SHOW_THEME)
                snprintf(text, sizeof text, "%s", theme_name(settings_count(i)));
            else if (r->show == SHOW_ONOFF)
                snprintf(text, sizeof text, "%s", settings_count(i) ? " ON" : "OFF");
            else
                snprintf(text, sizeof text, "%3d", settings_count(i));
            draw_value(c, SPANEL_COUNT_X, y, text,
                       k == sel && sel_field == FIELD_COUNT);
        }
        if (r->detail_max) {
            snprintf(text, sizeof text, "D%d", settings_detail(i));
            draw_value(c, SPANEL_DETAIL_X, y, text,
                       k == sel && sel_field == FIELD_DETAIL);
        }
    }

    /* arrows at the right when more rows lie above or below */
    if (top > 0)
        cv_text(c, SPANEL_ARROW_X, SPANEL_ROW_Y0, "^", COL_CYAN);
    if (top + shown_rows(page) < pg->rows)
        cv_text(c, SPANEL_ARROW_X,
                SPANEL_ROW_Y0 + (shown_rows(page) - 1) * SPANEL_ROW_PITCH, "v",
                COL_CYAN);

    for (int k = 0; k < pg->help_count; k++)
        draw_centred_line(c, SPANEL_Y + h - SPANEL_FOOT -
                             (pg->help_count - k) * PANEL_HELP_PITCH + 2,
                          pg->help[k], COL_WHITE);
}
