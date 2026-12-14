/*
 *  PicoCalc Ocean
 *  ===========================================
 *
 *  A 2D side-view ocean for the ClockworkPi PicoCalc, grown from the PicoCalc
 *  Aquarium. The sea is six screens wide (it wraps round) and two deep; the
 *  320 x 320 screen is a window on it that the arrow keys move. It holds
 *  schools of sardines and chromis, reef fish, sharks, jellyfish (some glow
 *  at night), seahorses, moray eels in the shipwreck, sea turtles, hermit
 *  crabs, blennies, snails and shrimp, among kelp, seagrass, sea fans,
 *  anemones, coral, rocks and vents. Light fades with depth, and the day
 *  turns to night and back. Life mode (off by default) adds hunger, growing
 *  up, young ones and old age.
 *
 *  Drawing is by dirty tiles (render.c): whatever moves marks the tiles under
 *  it, and only those are composed off-screen and sent to the LCD. The world
 *  (tank.c) runs in fixed ticks of TICK_US, so it keeps its speed when the
 *  screen cannot keep up; the screen then simply shows fewer frames.
 *
 *  Controls
 *      ARROWS ......... move the view while held
 *      F .............. feed: a pinch of food over the view
 *      SPACE .......... tap the glass: things nearby startle
 *      C / X .......... follow the next fish or turtle / look freely
 *      N .............. on to the next time of day
 *      E .............. edit the sea floor (see edit.h)
 *      F1 ............. open the sea life settings (see panel.h); F2 the
 *                       sounds, F3 the sea floor, F4 the world.
 *                       Changes act at once. The same key again
 *                       closes the panel and keeps the changes for this run
 *                       only; ENTER closes it and saves them to the SD card;
 *                       ESC closes it and drops them. On the sound page
 *                       SPACE plays the chosen sound
 *      ESC ............ back to the splash panel; ESC there asks to leave
 *                       for the PicoCalc UF2 Loader menu (only Y goes ahead,
 *                       any other key returns to the program)
 *      ~ (SHIFT+`) .... reboot into BOOTSEL (USB drive) mode at once, from
 *                       anywhere
 *      F5 ............. save the screen as OCEAnnnn.BMP on the SD card
 *      L (on the splash) load the settings, the layout, the user's pixel art
 *                       and the life state from the SD card
 *
 *  The sea is heard as well (sound.c): vent bubbles, the surf, a swish that
 *  follows the current, snapping shrimp and a whale far off. Each kind can be
 *  switched on or off with F2. The volume is the PicoCalc's own control.
 *
 *  The bottom left box (off by default, F4) shows frames a second, tiles
 *  sent per frame and the milliseconds a frame took, then the tile size,
 *  whether the second core sends, and the time of day: an A/B test of the
 *  tile size and the second core.
 *
 *  Files: aquarium_const.h holds every constant, platform.h is the whole
 *  interface to the machine, render.c the tile screen and drawing calls,
 *  tank.c the sea and the view, light.c the day and the depth, fish.c the
 *  fish, critters.c the other animals with ways of their own, dwellers.c
 *  snails and shrimp, jellies.c the jellyfish, plants.c and decor.c the sea
 *  floor, layout.c what stands where, edit.c edit mode, food.c the food,
 *  motes.c the marine snow, life.c life mode, art.c the pixel art, settings.c
 *  and panel.c the settings, sound.c the sounds, snapshot.c the snapshot.
 *  This file holds the main loop, the keys and the notices.
 *
 *  Author: Thomas Dzubin
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "platform.h"
#include "aquarium_const.h"
#include "art.h"
#include "battery.h"
#include "edit.h"
#include "layout.h"
#include "life.h"
#include "light.h"
#include "render.h"
#include "settings.h"
#include "panel.h"
#include "snapshot.h"
#include "sound.h"
#include "tank.h"
#include "theme.h"
#include "seasons.h"
#include "visitors.h"
#include "weather.h"

/* ===================================================================== */
/*  Forward declarations (so main() can sit at the top)                   */
/* ===================================================================== */
static void handle_key(int code, int down);
static void ask_to_leave(int code);
static void take_snapshot(void);
static int  pan_x(void);
static int  pan_y(void);
static void load_from_card(void);
static void leave(const char *msg, bool bootsel);
static void show_notice(const char *msg, uint32_t ms);
static void update_notice(uint32_t now_ms);
static void update_status(uint32_t now_ms);
static void compose_all(Canvas *c);
static void draw_box(Canvas *c, int x, int y, int w, int h);
static void draw_centred(Canvas *c, int x, int w, int y, const char *s,
                         uint16_t col);

/* ===================================================================== */
/*  State                                                                 */
/* ===================================================================== */
static bool        splash_on = true;
static bool        confirm_on;              /* "leave?" is being asked     */
static int         confirm_wait_key;        /* key that opened it, until
                                             * it is released (it repeats) */
static bool        f5_down;                 /* F5 is held (it repeats)     */
static bool        space_down;              /* Space is held (it repeats)  */
static bool        page_key_down[PANEL_PAGES]; /* F1..F4 held (they repeat) */
static bool        key_held[128];           /* letter keys (they repeat)   */
static char        notice_text[NOTICE_LEN]; /* for a notice made up here   */
static const char *notice;                  /* message box text, or NULL   */
static uint32_t    notice_end_ms;           /* when it goes; 0: it stays   */
static bool        held_left, held_right, held_up, held_down;

static char     status1[STATUS_LEN], status2[STATUS_LEN];   /* as drawn    */
static bool     status_was_on = true;
static bool     loaded_ok;
static uint32_t fps_start_ms;
static uint32_t present_ms;                 /* when the screen was last drawn */
static int      fps_frames, fps_tiles, fps_us;
static int      shown_fps, shown_tiles, shown_ms;

/* ===================================================================== */
/*  main                                                                  */
/* ===================================================================== */
int main(void)
{
    plat_init();
    settings_defaults();                /* the saved file waits for L      */
    layout_defaults();
    sound_init();                       /* starts the sound stream         */
    tank_init(plat_now_us());
    rd_set_world(tank_compose);
    rd_init();

    uint32_t last_us = plat_now_us();
    uint32_t key_us = last_us;
    uint32_t acc_us = 0;
    fps_start_ms = plat_now_ms();

    for (;;) {
        uint32_t now_us = plat_now_us();
        acc_us += now_us - last_us;
        last_us = now_us;

        if (now_us - key_us >= KEY_POLL_US) {
            int code, down;
            key_us = now_us;
            while (plat_key_poll(&code, &down))
                handle_key(code, down);
        }

        int ticks = 0;
        while (acc_us >= TICK_US && ticks < MAX_CATCHUP_TICKS) {
            tank_update(pan_x(), pan_y());
            edit_update();
            life_tick();
            acc_us -= TICK_US;
            ticks++;
        }
        if (acc_us >= TICK_US)
            acc_us = 0;                 /* too slow: drop the backlog     */

        sound_update();                 /* keep the sound stream fed       */
        {
            const char *t = edit_take_notice();

            if (!t)
                t = life_take_notice();
            if (t) {
                snprintf(notice_text, sizeof notice_text, "%s", t);
                show_notice(notice_text, NOTICE_LONG_MS);
            }
        }
        update_notice(plat_now_ms());
        update_status(plat_now_ms());
        battery_service(plat_now_ms());

        /* the power saver draws about 15 times a second, and sleeps
         * between: the ocean still moves at its own pace */
        int saver = settings_count(ROW_POWER) == POWER_SAVER ||
                    (settings_count(ROW_POWER) == POWER_AUTO && battery_on_battery());
        if (saver && !splash_on && !panel_is_open() && !edit_is_open() &&
            plat_now_ms() - present_ms < SAVER_FRAME_MS) {
            if (ticks == 0)
                plat_sleep_ms(IDLE_SLEEP_MS);
            continue;
        }
        present_ms = plat_now_ms();

        uint32_t t0 = plat_now_us();
        int tiles = rd_present(compose_all);
        if (tiles > 0) {
            fps_frames++;
            fps_tiles += tiles;
            fps_us += (int)(plat_now_us() - t0);
        } else if (ticks == 0) {
            plat_sleep_ms(IDLE_SLEEP_MS);
        }
    }
}

/* ===================================================================== */
/*  Keys                                                                  */
/* ===================================================================== */
static int pan_x(void)
{
    if (splash_on || panel_is_open() || confirm_on || edit_is_open())
        return 0;
    return (held_right ? 1 : 0) - (held_left ? 1 : 0);
}

static int pan_y(void)
{
    if (splash_on || panel_is_open() || confirm_on || edit_is_open())
        return 0;
    return (held_down ? 1 : 0) - (held_up ? 1 : 0);
}

static void let_go(void)
{
    held_left = held_right = held_up = held_down = false;
}

/* L on the splash: everything that was saved */
static void load_from_card(void)
{
    int got = 0;

    sound_hush();                       /* the SD read takes a while       */
    got |= settings_load_ok();
    got |= layout_load();
    got |= art_load_user() > 0;
    got |= theme_load_user() > 0;
    tank_layout_changed();
    tank_apply_settings();
    got |= life_load();
    loaded_ok = got != 0;
}

static void ask_to_leave(int code)
{
    confirm_on = true;
    confirm_wait_key = code;
    let_go();
    rd_dirty_rect(CONFIRM_X, CONFIRM_Y, CONFIRM_W, CONFIRM_H);
}

static void handle_key(int code, int down)
{
    if (down && code == '~')            /* no questions asked, from anywhere */
        leave("REBOOTING TO BOOTSEL...", true);

    if (confirm_on) {                   /* only Y leaves; any other key stays */
        if (code == confirm_wait_key) {
            if (!down)
                confirm_wait_key = 0;   /* the opening key is let go */
            return;
        }
        if (!down)
            return;
        if (code == 'y' || code == 'Y')
            leave("BACK TO THE LOADER...", false);
        confirm_on = false;
        rd_dirty_rect(CONFIRM_X, CONFIRM_Y, CONFIRM_W, CONFIRM_H);
        return;
    }

    if (code == PK_F5) {                /* one snapshot a press, not a repeat */
        if (!down)
            f5_down = false;
        else if (!f5_down) {
            f5_down = true;
            take_snapshot();
        }
        return;
    }

    if (code == ' ') {                  /* one press, not a repeat         */
        if (!down)
            space_down = false;
        else if (space_down)
            return;
        else
            space_down = true;
    }

    if (panel_page_for_key(code) >= 0) {    /* F1, F2: one press, not a repeat */
        int p = panel_page_for_key(code);

        if (!down) {
            page_key_down[p] = false;
            return;
        }
        if (page_key_down[p])
            return;
        page_key_down[p] = true;
    }

    if (splash_on) {                    /* any key but ESC starts the tank */
        if (!down)
            return;
        if (code == PK_ESC) {
            ask_to_leave(code);
            return;
        }
        splash_on = false;
        tank_reseed(plat_now_us());
        if (code == 'l' || code == 'L') {   /* load what was saved earlier */
            load_from_card();
            show_notice(loaded_ok ? NOTICE_LOADED : NOTICE_NOFILE, NOTICE_MS);
        }
        rd_dirty_rect(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H);
        if (panel_page_for_key(code) >= 0)  /* F1, F2: start with a page up */
            panel_open(panel_page_for_key(code));
        return;
    }

    if (panel_is_open()) {
        if (!down)
            return;
        int r = panel_key(code);
        if (r == PANEL_CHANGED) {
            tank_apply_settings();
            rd_dirty_rect(STATUS_X, STATUS_Y, STATUS_W, STATUS_H);
        } else if (r == PANEL_TEST) {
            sound_preview(panel_row());
        } else if (r == PANEL_LIVE) {       /* the running program only        */
            rd_dirty_rect(SPANEL_X, SPANEL_Y, SPANEL_W, SPANEL_H_MAX);
            show_notice(NOTICE_LIVE, NOTICE_MS);
        } else if (r == PANEL_SAVE) {
            rd_dirty_rect(SPANEL_X, SPANEL_Y, SPANEL_W, SPANEL_H_MAX);
            sound_hush();               /* the SD write takes a while      */
            int ok = settings_save();

            if (ok && life_on())
                life_save();
            show_notice(ok ? NOTICE_SAVED : NOTICE_NOCARD, NOTICE_MS);
        } else if (r == PANEL_CANCEL) {
            rd_dirty_rect(SPANEL_X, SPANEL_Y, SPANEL_W, SPANEL_H_MAX);
            if (settings_revert()) {    /* the changes were live: undo them */
                tank_apply_settings();
                rd_dirty_rect(STATUS_X, STATUS_Y, STATUS_W, STATUS_H);
                show_notice(NOTICE_DISCARDED, NOTICE_MS);
            }
        }
        return;
    }

    if (!down && code > 0 && code < 128)
        key_held[code] = false;
    if (edit_is_open()) {
        if (code > 0 && code < 128 && down) {
            if (key_held[code])
                return;                 /* a repeat                        */
            key_held[code] = true;
        }
        edit_key(code, down);
        return;
    }

    if (code == PK_LEFT)
        held_left = down;
    if (code == PK_RIGHT)
        held_right = down;
    if (code == PK_UP)
        held_up = down;
    if (code == PK_DOWN)
        held_down = down;
    if (code > 0 && code < 128) {       /* letters: one press, not a repeat */
        if (!down) {
            key_held[code] = false;
            return;
        }
        if (key_held[code])
            return;
        key_held[code] = true;
    }
    if (!down)
        return;

    switch (code) {
    case 'f':
    case 'F':
        tank_feed();
        life_pinch();
        return;
    case ' ':
        tank_tap();
        return;
    case 'c':
    case 'C':
        if (tank_follow_next()) {
            snprintf(notice_text, sizeof notice_text, NOTICE_FOLLOW,
                     tank_follow_name());
            show_notice(notice_text, NOTICE_MS);
        } else {
            show_notice(NOTICE_NOBODY, NOTICE_MS);
        }
        return;
    case 'x':
    case 'X':
        if (tank_following()) {
            tank_follow_stop();
            show_notice(NOTICE_UNFOLLOW, NOTICE_MS);
        }
        return;
    case 'n':
    case 'N':
        light_next();
        snprintf(notice_text, sizeof notice_text, "%s", light_phase_name());
        show_notice(notice_text, NOTICE_MS);
        return;
    case 'e':
    case 'E':
        let_go();
        if (rd_zoom() != ZOOM_DEFAULT) {    /* edit at the usual size      */
            tank_set_zoom(ZOOM_DEFAULT);
            show_notice(NOTICE_ZOOM_RESET, NOTICE_MS);
        }
        edit_open();
        return;
    case '+':
    case '=':
    case 'z':
    case '-':
    case '_':
    case 'Z': {
        int in = code == '+' || code == '=' || code == 'z';
        int z = rd_zoom() + (in ? 1 : -1);

        if (z < 0 || z >= ZOOM_LEVELS) {
            snprintf(notice_text, sizeof notice_text, in ? NOTICE_ZOOM_MAX : NOTICE_ZOOM_MIN,
                     rd_zoom_pct());
        } else {
            tank_set_zoom(z);
            snprintf(notice_text, sizeof notice_text, NOTICE_ZOOM, rd_zoom_pct());
        }
        show_notice(notice_text, NOTICE_MS);
        return;
    }
    case 't':
    case 'T':
        settings_set_count(ROW_THEME, (settings_count(ROW_THEME) + 1) % theme_count());
        tank_apply_settings();
        snprintf(notice_text, sizeof notice_text, NOTICE_THEME,
                 theme_name(settings_count(ROW_THEME)));
        show_notice(notice_text, NOTICE_MS);
        return;
    case 'w':
    case 'W':
        weather_next();
        snprintf(notice_text, sizeof notice_text, NOTICE_WEATHER, weather_name());
        show_notice(notice_text, NOTICE_MS);
        return;
    case 's':
    case 'S':
        seasons_next();
        snprintf(notice_text, sizeof notice_text, NOTICE_SEASON, seasons_name());
        show_notice(notice_text, NOTICE_MS);
        return;
    case 'v':
    case 'V': {
        const char *who = visitors_call();

        show_notice(who ? who : NOTICE_NO_VISITORS, NOTICE_MS);
        return;
    }
    case 'k':
    case 'K':
        sound_hush();                   /* the SD write takes a while      */
        show_notice(theme_save() ? NOTICE_THEMES_SAVED : NOTICE_NOCARD, NOTICE_MS);
        return;
    }

    if (panel_page_for_key(code) >= 0) {
        let_go();
        panel_open(panel_page_for_key(code));
    } else if (code == PK_ESC) {
        splash_on = true;
        let_go();
        rd_dirty_rect(SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H);
    }
}

/* F5: save the screen as it is now, then say so (or say it failed) */
static void take_snapshot(void)
{
    char name[SNAP_NAME_LEN];

    let_go();
    sound_hush();                       /* the SD write takes a while      */
    if (snapshot_save(compose_all, name)) {
        snprintf(notice_text, sizeof notice_text, NOTICE_SNAP_OK, name);
        show_notice(notice_text, NOTICE_MS);
    } else {
        show_notice(NOTICE_SNAP_FAILED, NOTICE_MS);
    }
}

/* show a notice, give it time to be read, then go; does not return */
static void leave(const char *msg, bool bootsel)
{
    sound_hush();
    show_notice(msg, 0);
    rd_present(compose_all);
    plat_sleep_ms(REBOOT_MS);
    if (bootsel)
        plat_bootsel();
    plat_exit_to_loader();
}

/* ===================================================================== */
/*  Notice box: a short message that goes by itself after ms (0: stays)   */
/* ===================================================================== */
static void show_notice(const char *msg, uint32_t ms)
{
    notice = msg;
    notice_end_ms = ms ? plat_now_ms() + ms : 0;
    rd_dirty_rect(NOTICE_X, NOTICE_Y, NOTICE_W, NOTICE_H);
}

static void update_notice(uint32_t now_ms)
{
    if (notice && notice_end_ms && (int32_t)(now_ms - notice_end_ms) >= 0) {
        notice = NULL;
        rd_dirty_rect(NOTICE_X, NOTICE_Y, NOTICE_W, NOTICE_H);
    }
}

/* ===================================================================== */
/*  Status box: figures are worked out once a second, text redrawn only   */
/*  when it changes                                                       */
/* ===================================================================== */
static void update_status(uint32_t now_ms)
{
    uint32_t span = now_ms - fps_start_ms;

    if (span >= FPS_PERIOD_MS) {
        shown_fps = (int)((uint32_t)fps_frames * 1000u / span);
        shown_tiles = fps_frames ? fps_tiles / fps_frames : 0;
        shown_ms = fps_frames ? fps_us / fps_frames / 1000 : 0;
        fps_frames = fps_tiles = fps_us = 0;
        fps_start_ms = now_ms;
    }

    bool on = settings_count(ROW_STATUS) != 0;
    if (on != status_was_on) {
        status_was_on = on;
        rd_dirty_rect(STATUS_X, STATUS_Y, STATUS_W, STATUS_H);
    }
    if (!on)
        return;

    char l1[STATUS_LEN], l2[STATUS_LEN];
    snprintf(l1, sizeof l1, "FPS %2d TILES %3d MS %3d", shown_fps,
             shown_tiles, shown_ms);
    snprintf(l2, sizeof l2, "TILE %2d %s %s B%2d", rd_tile(),
             rd_async() ? "CORE2" : "CORE1", light_phase_name(),
             tank_bubble_count());

    if (strcmp(l1, status1) != 0 || strcmp(l2, status2) != 0) {
        strcpy(status1, l1);
        strcpy(status2, l2);
        rd_dirty_rect(STATUS_X, STATUS_Y, STATUS_W, STATUS_H);
    }
}

/* ===================================================================== */
/*  Drawing: the tank, the status box, then the panels on top             */
/* ===================================================================== */
static void draw_box(Canvas *c, int x, int y, int w, int h)
{
    cv_rect(c, x, y, w, h, PANEL_FILL);
    cv_frame(c, x, y, w, h, PANEL_BORDER);
}

static void draw_centred(Canvas *c, int x, int w, int y, const char *s,
                         uint16_t col)
{
    cv_text(c, x + (w - (int)strlen(s) * GLYPH_W) / 2, y, s, col);
}

static void compose_all(Canvas *world)
{

    Canvas *c = world;                      /* screen coordinates; the sea
                                             * is already drawn under it   */

    if (settings_count(ROW_STATUS)) {
        cv_rect(c, STATUS_X, STATUS_Y, STATUS_W, STATUS_H, COL_BLACK);
        cv_text(c, STATUS_TEXT_X, STATUS_TEXT_Y1, status1, COL_GREEN);
        cv_text(c, STATUS_TEXT_X, STATUS_TEXT_Y2, status2, COL_GREEN);
    }

    life_compose(c);
    battery_compose(c);
    edit_compose(c);
    panel_compose(c);

    if (splash_on) {
        draw_box(c, SPLASH_X, SPLASH_Y, SPLASH_W, SPLASH_H);
        for (int i = 0; i < SPLASH_LINE_COUNT; i++)
            draw_centred(c, SPLASH_X, SPLASH_W,
                         SPLASH_LINE_Y0 + i * SPLASH_LINE_PITCH,
                         SPLASH_LINES[i].text, SPLASH_LINES[i].col);
    }

    if (notice) {
        draw_box(c, NOTICE_X, NOTICE_Y, NOTICE_W, NOTICE_H);
        draw_centred(c, NOTICE_X, NOTICE_W, NOTICE_TEXT_Y, notice, COL_YELLOW);
    }

    if (confirm_on) {
        draw_box(c, CONFIRM_X, CONFIRM_Y, CONFIRM_W, CONFIRM_H);
        draw_centred(c, CONFIRM_X, CONFIRM_W, CONFIRM_TITLE_Y, CONFIRM_TITLE,
                     COL_YELLOW);
        draw_centred(c, CONFIRM_X, CONFIRM_W, CONFIRM_HELP_Y, CONFIRM_HELP,
                     COL_WHITE);
    }
}
