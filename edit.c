/*
 * edit.c - edit mode (see edit.h). Portable C.
 */
#include <stdio.h>
#include <string.h>

#include "aquarium_const.h"
#include "edit.h"
#include "layout.h"
#include "platform.h"
#include "render.h"
#include "settings.h"
#include "sound.h"
#include "tank.h"
#include "world.h"

static int         is_open;
static int         mark_x;              /* world x of the marker            */
static int         kind;                /* LK_ to put down                  */
static int         held;                /* -1, 0 or 1: Left or Right held   */
static int         drawn_sx = -100, drawn_sy;
static const char *notice;
static char        notice_buf[NOTICE_LEN];

#define MARK_HW   7                     /* half width of the marker         */
#define MARK_H   14

static void mark_box(void)
{
    rd_dirty_rect(EDIT_BOX_X, EDIT_BOX_Y, EDIT_BOX_W, EDIT_BOX_H);
}

static void mark_marker(void)
{
    rd_dirty_rect(drawn_sx - MARK_HW - EDIT_PICK_R, drawn_sy - MARK_H - 2,
                  2 * (MARK_HW + EDIT_PICK_R) + 1, MARK_H + 6);
}

/* where the marker is on the screen */
static void marker_screen(int *sx, int *sy)
{
    int vx, vy;

    tank_view(&vx, &vy);
    *sx = wrap_dx(vx, mark_x);
    *sy = tank_sand_top(mark_x) - vy;
}

/* keep the marker in view: move the view when it nears an edge */
static void follow_marker(void)
{
    int vx, vy, sx = 0, sy = 0;

    tank_view(&vx, &vy);
    int want_y = tank_sand_top(mark_x) + 14 - VIEW_H;  /* the sea floor   */

    if (vy < want_y - 4 || vy > want_y + 4)
        vy = want_y;
    sx = wrap_dx(vx, mark_x);
    if (sx < 40)
        vx = mark_x - 40;
    else if (sx > VIEW_W - 40)
        vx = mark_x - (VIEW_W - 40);
    tank_set_view(wrap_x(vx), vy);
    (void)sy;
}

void edit_open(void)
{
    int vx, vy;

    is_open = 1;
    held = 0;
    tank_follow_stop();
    tank_view(&vx, &vy);
    mark_x = wrap_x(vx + VIEW_W / 2);
    follow_marker();
    mark_box();
    rd_dirty_all();
}

int edit_is_open(void)
{
    return is_open;
}

static void say(const char *s)
{
    notice = s;
}

static void layout_changed(void)
{
    tank_layout_changed();
    tank_apply_settings();
    mark_box();
}

int edit_key(int code, int down)
{
    if (!is_open)
        return 0;
    if (code == PK_LEFT || code == PK_RIGHT) {
        int d = code == PK_LEFT ? -1 : 1;

        if (down) {
            held = d;
            mark_marker();
            mark_x = wrap_x(mark_x + d * EDIT_STEP);
            follow_marker();
        } else if (held == d) {
            held = 0;
        }
        return 1;
    }
    if (!down)
        return 1;
    switch (code) {
    case PK_TAB:
        kind = (kind + 1) % LAYOUT_KINDS;
        mark_box();
        break;
    case PK_UP:
        kind = (kind + LAYOUT_KINDS - 1) % LAYOUT_KINDS;
        mark_box();
        break;
    case PK_DOWN:
        kind = (kind + 1) % LAYOUT_KINDS;
        mark_box();
        break;
    case PK_ENTER:
        if (layout_add(kind, mark_x)) {
            snprintf(notice_buf, sizeof notice_buf, "ADDED: %s", LAYOUT_NAME[kind]);
            say(notice_buf);
            layout_changed();
        } else {
            say("NO ROOM FOR MORE OF THOSE");
        }
        break;
    case PK_BKSP:
    case PK_DEL: {
        int i = layout_nearest(mark_x, EDIT_PICK_R);

        if (i >= 0) {
            snprintf(notice_buf, sizeof notice_buf, "TAKEN AWAY: %s",
                     LAYOUT_NAME[layout_item(i)->kind]);
            layout_remove(i);
            say(notice_buf);
            layout_changed();
        } else {
            say("NOTHING HERE TO TAKE");
        }
        break;
    }
    case 's':
    case 'S':
        sound_hush();
        say(layout_save() ? "LAYOUT SAVED" : NOTICE_NOCARD);
        break;
    case 'r':
    case 'R':
        layout_defaults();
        for (int k = 0; k < LAYOUT_KINDS; k++)
            settings_set_count(LAYOUT_ROW[k], SETTING_ROWS[LAYOUT_ROW[k]].count_def);
        layout_refresh();
        say("STARTING LAYOUT BACK");
        layout_changed();
        break;
    case 'e':
    case 'E':
    case PK_ESC:
        is_open = 0;
        held = 0;
        mark_marker();
        mark_box();
        break;
    }
    return 1;
}

void edit_update(void)
{
    static int rep;

    if (!is_open)
        return;
    if (held && ++rep >= 2) {           /* held: keeps moving              */
        rep = 0;
        mark_marker();
        mark_x = wrap_x(mark_x + held * 3);
        follow_marker();
    }
    int sx, sy;

    marker_screen(&sx, &sy);
    if (sx != drawn_sx || sy != drawn_sy) {
        mark_marker();
        drawn_sx = sx;
        drawn_sy = sy;
        mark_marker();
    }
}

const char *edit_take_notice(void)
{
    const char *n = notice;

    notice = 0;
    return n;
}

void edit_compose(Canvas *ui)
{
    if (!is_open)
        return;

    int sx, sy;

    marker_screen(&sx, &sy);
    /* the marker: a downward arrow over the sand, and the pick range */
    for (int r = 0; r < MARK_HW; r++)
        cv_hline(ui, sx - r, sy - 3 - r, 2 * r + 1, COL_EDIT_MARK);
    cv_vline(ui, sx, sy - MARK_H, MARK_H - 3, COL_EDIT_MARK);
    cv_hline(ui, sx - EDIT_PICK_R, sy + 1, 3, COL_EDIT_PICK);
    cv_hline(ui, sx + EDIT_PICK_R - 2, sy + 1, 3, COL_EDIT_PICK);
    int near = layout_nearest(mark_x, EDIT_PICK_R);

    if (near >= 0) {
        int vx, vy;

        tank_view(&vx, &vy);
        int nx = wrap_dx(vx, layout_item(near)->x);

        cv_frame(ui, nx - 3, sy - 2, 7, 5, COL_EDIT_PICK);
    }

    if (!cv_overlaps(ui, EDIT_BOX_X, EDIT_BOX_Y, EDIT_BOX_X + EDIT_BOX_W - 1,
                     EDIT_BOX_Y + EDIT_BOX_H - 1))
        return;
    char line[48];

    cv_rect(ui, EDIT_BOX_X, EDIT_BOX_Y, EDIT_BOX_W, EDIT_BOX_H, PANEL_FILL);
    cv_frame(ui, EDIT_BOX_X, EDIT_BOX_Y, EDIT_BOX_W, EDIT_BOX_H, PANEL_BORDER);
    snprintf(line, sizeof line, "EDIT  PUT: %s (%d/%d)", LAYOUT_NAME[kind],
             settings_count(LAYOUT_ROW[kind]), LAYOUT_KIND_MAX[kind]);
    cv_text(ui, EDIT_BOX_X + 6, EDIT_BOX_Y + 5, line, COL_CYAN);
    cv_text(ui, EDIT_BOX_X + 6, EDIT_BOX_Y + 19,
            "L/R MOVE  TAB KIND  ENTER PUT", COL_WHITE);
    cv_text(ui, EDIT_BOX_X + 6, EDIT_BOX_Y + 31,
            "BKSP TAKE  S SAVE  R RESET", COL_WHITE);
    cv_text(ui, EDIT_BOX_X + 6, EDIT_BOX_Y + 43, "E/ESC: DONE", COL_WHITE);
}
