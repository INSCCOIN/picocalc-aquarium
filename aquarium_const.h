/*
 * aquarium_const.h - every constant of PicoCalc Ocean: version, colours,
 * world geometry, timing, screen positions and tables. The .c files hold only
 * code, so a new constant or a moved box goes here. (The hand-drawn pixel art
 * is in art_const.h.)
 *
 * Author: Thomas Dzubin (the aquarium); the ocean rework builds on it.
 */
#ifndef AQUARIUM_CONST_H
#define AQUARIUM_CONST_H

#include <stdint.h>

#include "platform.h"     /* the PK_ key codes the panel pages use */

/* Shown on the splash panel; the firmware build reads it from this line, so
 * keep it in the form  #define VERSION "V0.05A"  on one line. */
#define VERSION "V0.05A"

/* ------------------------------------------------------------------ */
/*  Pixel format: RGB565, as the LCD wants it                           */
/* ------------------------------------------------------------------ */
#define PIX(r, g, b) \
    ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* ------------------------------------------------------------------ */
/*  Geometry. The ocean is six screens wide and three deep; the screen  */
/*  shows a 320 x 320 window of it. The world wraps round sideways (the */
/*  right edge joins the left), so there are no walls; it does not wrap */
/*  up and down: the surface is at the top and the sea floor at the     */
/*  bottom.                                                             */
/* ------------------------------------------------------------------ */
#define VIEW_W        320       /* LCD size in pixels                    */
#define VIEW_H        320
#define WORLD_W      1920       /* six screens wide                      */
#define WORLD_H       960       /* three screens deep                    */
#define OBJ_REACH     160       /* the widest thing's half width: things
                                 * this close to the seam are drawn on both
                                 * sides of it                           */

/* Dirty tiles: 16 x 16 (the default) or 32 x 32, chosen in the settings. */
#define TILE_SMALL     16
#define TILE_LARGE     32
#define TILES_X_MAX   (VIEW_W / TILE_SMALL)     /* 20                     */
#define TILES_Y_MAX   (VIEW_H / TILE_SMALL)
#define RUN_BUF_PIXELS (VIEW_W * TILE_LARGE)    /* one row of large tiles */

#define VIEW_START_X  800       /* the view starts over the reef ...     */
#define VIEW_START_Y  (SAND_BASE_Y + 14 - VIEW_H) /* ... looking at the reef */
#define PAN_PX_PER_TICK 8       /* pan speed while a key is held         */

/* zoom: screen pixels per world pixel, ZOOM_IN_TAB / ZOOM_OUT_TAB, for
 * 50%, 100%, 200% and 400%; the world is composed in a scratch buffer */
#define ZOOM_LEVELS     4
#define ZOOM_IN_TAB     { 1, 1, 2, 4 }
#define ZOOM_OUT_TAB    { 2, 1, 1, 1 }
#define ZOOM_DEFAULT    1
#define ZOOM_SCRATCH_PIXELS (RUN_BUF_PIXELS / 2)

/* following a fish: the view moves when the fish leaves the middle box */
#define FOLLOW_BOX_X   60       /* half width of the box                 */
#define FOLLOW_BOX_Y   50
#define FOLLOW_STEP     6       /* most the view moves a tick            */

/* ------------------------------------------------------------------ */
/*  Timing                                                              */
/* ------------------------------------------------------------------ */
#define TICK_US          33333  /* one world update (about 30 a second)  */
#define TICKS_PER_SEC       30
#define MAX_CATCHUP_TICKS    3  /* ticks run per frame when behind       */
#define KEY_POLL_US      30000  /* the keyboard read costs about 3 ms    */
#define IDLE_SLEEP_MS        1  /* pause when nothing is due             */
#define FPS_PERIOD_MS     1000  /* frame-rate figure refresh             */
#define REBOOT_MS          300  /* a leaving notice stays this long      */

/* ------------------------------------------------------------------ */
/*  Text and panel colours (full strength only: no dim greys)           */
/* ------------------------------------------------------------------ */
#define COL_BLACK     PIX(  0,   0,   0)
#define COL_WHITE     PIX(235, 235, 235)
#define COL_GREEN     PIX( 90, 235, 130)
#define COL_YELLOW    PIX(255, 225,  70)
#define COL_CYAN      PIX(120, 225, 255)
#define COL_RED       PIX(255,  60,  60)
#define COL_PINK      PIX(255, 130, 190)
#define COL_GREY      PIX(140, 150, 165)
#define PANEL_FILL    PIX(  0,  25,  90)
#define PANEL_BORDER  PIX(235, 235, 235)

/* ------------------------------------------------------------------ */
/*  Water, surface and sky. The water is a gradient from bright         */
/*  tropical blue at the top to deep blue at the bottom; the light      */
/*  (light.c) then darkens it, and everything in it, with depth and     */
/*  with the time of day.                                               */
/* ------------------------------------------------------------------ */
#define SURFACE_Y           24  /* the mean height of the surface line   */
#define SURFACE_SHADE_ROWS   2  /* lighter rows just under the surface   */
#define SURF_BAND_TOP       (SURFACE_Y - 8)     /* rows the waves reach  */
#define SURF_BAND_BOT       (SURFACE_Y + 8)
#define SURFACE_COL    PIX(225, 252, 255)
#define SURFACE_SHADE  PIX(120, 205, 240)
#define SURFACE_GLINT  PIX(255, 255, 255)
#define WATER_TOP_R   80        /* water colour just under the surface   */
#define WATER_TOP_G  200
#define WATER_TOP_B  235
#define WATER_BOT_R   20        /* water colour at the reef's depth      */
#define WATER_BOT_G   85
#define WATER_BOT_B  165
#define WATER_DEEP_R   6        /* water colour at the trench floor      */
#define WATER_DEEP_G  24
#define WATER_DEEP_B  70

/* waves: two sines along the surface, in pixels up or down, and how often
 * the surface band is redrawn (ticks) */
#define WAVE_AMP1        2
#define WAVE_AMP2        1
#define WAVE_K1          7      /* cycles along the whole world          */
#define WAVE_K2         31
#define WAVE_T1          3      /* phase steps a tick                    */
#define WAVE_T2          5
#define WAVE_RATE        3
/* ripples where a bubble pops or food lands: a ring of raised surface that
 * runs outward and dies away */
#define RIPPLES_MAX      8
#define RIPPLE_LIFE     45      /* ticks                                 */
#define RIPPLE_SPEED     1      /* pixels outward a tick                 */
#define RIPPLE_AMP       3      /* height when new                       */

/* ------------------------------------------------------------------ */
/*  Light: depth and the time of day. The world's rows are cut into     */
/*  LIGHT_BANDS bands; every pixel in a band is multiplied by the       */
/*  band's red, green and blue factors (out of 256) after the scene is  */
/*  drawn. Deeper bands lose red first, then green; at night all lose   */
/*  most of their light, leaving a dim blue moonlight. Glowing things   */
/*  are drawn after that, so they stay bright.                          */
/* ------------------------------------------------------------------ */
#define LIGHT_BANDS        48
#define LIGHT_BAND_ROWS    (WORLD_H / LIGHT_BANDS)      /* 20             */
#define LIGHT_SKY_BANDS     1   /* bands of sky above the water: not dimmed
                                 * by depth                              */
#define DEPTH_R_MIN       170   /* factors at the reef's depth, of 256   */
#define DEPTH_G_MIN       200
#define DEPTH_B_MIN       232
#define DARK_R             56   /* and at the trench floor: the dark zone */
#define DARK_G             74
#define DARK_B            128
#define NIGHT_R            56   /* the light left at full night          */
#define NIGHT_G            74
#define NIGHT_B           140
#define LIGHT_STEP          4   /* a light change smaller than this waits */
#define LIGHT_CHECK_TICKS  15   /* how often the light is worked out     */

/* the day: its length is a setting (the DAY LENGTH row, in minutes; 0 holds
 * the time where it is). A day is 65536 phase steps: day, dusk, night, dawn.
 * The light is full from DAWN_END to DUSK_START, none from NIGHT_START to
 * NIGHT_END, and ramps between. N jumps to the next of the four. */
#define DAY_PHASES        65536u
#define DUSK_START        26000u
#define NIGHT_START       33000u
#define NIGHT_END         58500u
#define DAWN_END          65535u
static const uint32_t DAY_JUMP[4] = { 4000u, DUSK_START + 1500u,
                                      NIGHT_START + 4000u, NIGHT_END + 1500u };
#define DAY_LENGTHS        5
static const uint8_t DAY_LENGTH_MIN[DAY_LENGTHS] = { 0, 5, 10, 30, 60 };
static const char *const DAY_NAMES[DAY_LENGTHS] = {
    "HOLD", "5 MIN", "10 MIN", "30 MIN", "60 MIN"
};
#define NIGHT_LIGHT       110   /* below this light, it counts as night  */
#define SKY_DAY       PIX(150, 210, 250)
#define SKY_DUSK      PIX(250, 150,  90)
#define SKY_NIGHT     PIX(  8,  14,  40)
#define COL_MOON      PIX(235, 235, 210)
#define COL_STAR      PIX(200, 210, 255)

/* ------------------------------------------------------------------ */
/*  Sand: the sea floor rolls in long dunes with small ripples, and     */
/*  joins up where the world wraps (every period divides WORLD_W).      */
/* ------------------------------------------------------------------ */
#define SAND_BASE_Y   606       /* mean height of the sand surface       */
#define SAND_A1         9       /* long dune, pixels up or down          */
#define SAND_A2         2       /* short ripple, pixels up or down       */
#define SAND_K1         5       /* dunes along the whole world           */
#define SAND_K2        80       /* ripples along the whole world         */
#define SAND_MIN_Y    (SAND_BASE_Y - SAND_A1 - SAND_A2)  /* highest sand */
#define SAND_SKIN      10       /* rows of sand above the rock under it  */

/* the trench: a gap in the reef shelf that falls to the dark zone. Its
 * slopes are SLOPE wide, its floor FLOOR_W, and the reef's items are spread
 * over the rest of the world (layout.c moves them out of it). */
#define TRENCH_X0     1180      /* where the slope down begins           */
#define TRENCH_SLOPE   130
#define TRENCH_FLOOR_W 220
#define TRENCH_W      (2 * TRENCH_SLOPE + TRENCH_FLOOR_W)
#define TRENCH_FLOOR_Y 922      /* depth of its floor                    */
#define TRENCH_MID_X  (TRENCH_X0 + TRENCH_W / 2)
#define DARK_ZONE_Y    680      /* below this is the dark zone           */
#define SAND_COL_COUNT  8

/* ------------------------------------------------------------------ */
/*  Water current: two slow sines added; the result moves things        */
/*  sideways, in 1/256 pixel per tick. A phase runs 0..255 in a cycle.  */
/*  Along the world the phase must come round whole (it wraps).         */
/* ------------------------------------------------------------------ */
#define CUR_TIME_DIV1   6       /* slow tide: one phase step per 6 ticks */
#define CUR_K1         20       /* cycles along the whole world          */
#define CUR_AMP1       48
#define CUR_TIME_DIV2   3       /* faster local eddy                     */
#define CUR_K2         60
#define CUR_Y_DIV2      4
#define CUR_AMP2       24
#define CURRENT_LEVELS  5       /* strength 0 (still water) to 4          */
static const int16_t CURRENT_SCALE[CURRENT_LEVELS] = { 0, 128, 256, 384, 512 };
static const uint8_t PLANT_CURRENT_PCT[CURRENT_LEVELS] = { 100, 100, 100, 150, 220 };

/* ------------------------------------------------------------------ */
/*  Vents and bubbles: vents on the sea floor let out streams of        */
/*  bubbles that rise all the way to the surface and pop.               */
/* ------------------------------------------------------------------ */
#define BUBBLES_MAX           96        /* size of the bubble pool       */
#define BUBBLE_LIFE_TICKS    420        /* about how long a bubble rises */
#define BUBBLER_JITTER         3        /* start x spread, pixels        */
#define BUBBLE_VY_BASE       200        /* rise speed, 1/256 px per tick */
#define BUBBLE_VY_PER_R       60        /* extra rise speed per radius   */
#define BUBBLE_WOB_PH_STEP     6        /* wobble phase per tick         */
#define BUBBLE_WOB_SHIFT       2        /* wobble strength               */
#define BUBBLE_R_COUNT         8
static const uint8_t BUBBLE_R_TABLE[BUBBLE_R_COUNT] = { 1, 1, 1, 2, 2, 2, 3, 4 };
#define BUBBLE_R_MAX           4
#define COL_BUBBLE_FILL  PIX(160, 225, 250)
#define COL_BUBBLE_RING  PIX(215, 245, 255)
#define COL_BUBBLE_GLINT PIX(255, 255, 255)

/* ------------------------------------------------------------------ */
/*  Marine snow: slow motes sinking through the water near the view.    */
/*  At night (detail 2) some of them glow.                              */
/* ------------------------------------------------------------------ */
#define MOTES_MAX             64
#define MOTE_MARGIN           40        /* they live this far round the view */
#define MOTE_SINK_MIN         20        /* 1/256 pixel a tick            */
#define MOTE_SINK_MAX         60
#define MOTE_GLOW_PERCENT     30        /* of them glow at night (detail 2) */
#define COL_MOTE         PIX(215, 230, 235)
#define COL_MOTE_DIM     PIX(150, 185, 200)
#define COL_MOTE_GLOW    PIX(120, 255, 230)
#define COL_MOTE_GLOW2   PIX( 60, 170, 255)

/* ------------------------------------------------------------------ */
/*  Food: F drops a pinch of flakes at the surface over the view. They  */
/*  sink and drift with the current; fish chase and eat them; what      */
/*  reaches the sand lies there for the crabs, snails and shrimp, then  */
/*  goes. With the surface out of view the flakes start at the top of   */
/*  the view instead.                                                   */
/* ------------------------------------------------------------------ */
#define FOOD_MAX              48
#define FOOD_PINCH            12        /* flakes a press                */
#define FOOD_SPREAD          110        /* half width of the pinch       */
#define FOOD_SINK_MIN         35        /* 1/256 pixel a tick            */
#define FOOD_SINK_MAX         70
#define FOOD_CURRENT_PCT      60        /* how much the current moves them */
#define FOOD_SETTLED_TICKS  1800        /* a minute on the sand          */
#define FOOD_SEE_FISH        120        /* a fish sees a flake this far   */
#define FOOD_SEE_FLOOR       150        /* a crawler smells one this far  */
#define FOOD_BITE              4        /* close enough to eat           */
#define FOOD_HUNGER_EAT       70        /* hunger taken away by a flake  */
static const uint16_t FOOD_COLS[4] = {
    PIX(230, 120, 60), PIX(240, 200, 80), PIX(200, 80, 60), PIX(150, 200, 90)
};

/* ------------------------------------------------------------------ */
/*  Sound: everything is synthesized as it is needed, nothing recorded. */
/*  Plops (bubbles) are a sine that rises a little and dies away        */
/*  quickly. Two quiet beds run all the time, the surf's slow wash and  */
/*  a swish that follows the water current. Snapping shrimp crackle now */
/*  and then, and far away a whale sings. The speakers are weak below   */
/*  about 800 Hz and shrill above about 2 kHz, so the notes sit between. */
/* ------------------------------------------------------------------ */
#define SOUND_RATE          32000   /* samples a second, one channel      */
#define SOUND_TARGET_FRAMES  3600   /* keep this much queued (about 112 ms) */
#define SOUND_CHUNK           256   /* samples made in one pass           */
#define SOUND_MIN_FILL        128   /* do not bother with less than this  */
#define SOUND_VOICES            6   /* plops that can ring at once        */
#define SOUND_PENDING_MAX      12   /* sounds waiting for their moment    */
#define SOUND_GAIN           7000   /* overall level, 1/32768             */
#define SOUND_KEEP_PERCENT     25   /* share of bubble events that sound  */
#define SOUND_SINE_BITS         8   /* the sine table has 256 entries     */
#define SOUND_JITTER_PERCENT    8   /* pitch spread between plops         */
#define SOUND_END_LEVEL        40   /* a voice below this level has ended */

#define SOUND_BLOOP             0   /* a bubble leaves a vent             */
#define SOUND_PIP               1   /* a bubble pops at the surface       */
#define SOUND_SNAP              2   /* a snapping shrimp's click          */
#define SOUND_WHALE             3   /* a note of the whale's song         */
#define SOUND_FEED              4   /* flakes land on the water           */

static const int16_t BLOOP_HZ[BUBBLE_R_MAX + 1] = { 0, 1300, 1100,  950,  800 };
static const int16_t PIP_HZ[BUBBLE_R_MAX + 1]   = { 0, 1500, 1300, 1100,  950 };
#define BLOOP_AMP          14000    /* start level, 1/32768               */
#define BLOOP_TAU_MS          14    /* time to fade to 1/e                */
#define BLOOP_RISE_PERCENT    40    /* pitch climbs this much ...         */
#define BLOOP_RISE_MS         16    /* ... over this long                 */
#define PIP_AMP             9000
#define PIP_TAU_MS             4
#define PIP_RISE_PERCENT       0
#define PIP_RISE_MS            1

/* a voice: pitch, start level, fade time, pitch change (percent, may be
 * negative) and the time it takes, and a soft start (ms, 0: none) */
typedef struct {
    int16_t hz, amp, tau_ms, rise_percent, rise_ms, attack_ms;
} SineSound;

static const SineSound SOUND_SNAP_VOICE  = { 1900, 12000,  2,   0,   1,   0 };
static const SineSound SOUND_FEED_VOICE  = { 1700,  7000,  6,  20,   5,   0 };
/* a whale's phrase: notes that glide, one after another */
#define WHALE_NOTES            4
static const SineSound WHALE_NOTE[WHALE_NOTES] = {
    {  820, 9000, 700,  30, 600, 250 },
    { 1060, 8000, 600, -25, 550, 200 },
    {  900, 8500, 800,  35, 700, 300 },
    {  980, 7000, 900, -30, 800, 300 }
};
static const int16_t WHALE_GAP_MS[WHALE_NOTES] = { 0, 900, 1700, 2700 };
#define SNAP_BURST_MIN          3   /* clicks in a crackle               */
#define SNAP_BURST_MAX          7
#define SNAP_GAP_MAX_MS        90   /* between clicks                    */

#define PREVIEW_PIP_GAP_MS   260
#define PREVIEW_BUBBLE_R       2
#define BED_PREVIEW_MS      2500
#define SWISH_PREVIEW_STRENGTH 150

/* how long between one now and then sound and the next, in milliseconds */
#define SNAP_MIN_MS         4000
#define SNAP_MAX_MS        14000
#define WHALE_MIN_MS       45000
#define WHALE_MAX_MS       90000

/* the two beds: band filters, a level, and for the surf a slow swell made of
 * two sines (phase units added to each a chunk, 65536 a cycle) */
#define FILTER_A_HI         8000    /* about 1400 Hz */
#define FILTER_A_LO         4764    /*  800 Hz */
#define FILTER_LEVEL        6000
#define FILTER_LFO1           90    /* about a 6 second swell, like waves */
#define FILTER_LFO2           55    /* and a 9 second one                 */
#define FILTER_BASE          130    /* of 256: the steady part            */
#define FILTER_SWELL          70    /* of 256: each sine's share          */
#define SWISH_A_HI          7389    /* 1300 Hz */
#define SWISH_A_LO          3641    /*  600 Hz */
#define SWISH_LEVEL         8000
#define SWISH_SMOOTH_SHIFT     5    /* the swish follows the current slowly */
#define CURRENT_LEVEL_SCALE    3    /* the current times this, 255 at
                                     * most, sets the swish level         */
#define SWISH_PROBE_Y        300    /* where in the water the current is read */

/* ------------------------------------------------------------------ */
/*  Status box and the notice box                                       */
/* ------------------------------------------------------------------ */
/* The status box sits at the bottom: the top 50 pixel rows of the test
 * PicoCalc cannot be read. */
#define STATUS_X        2
#define STATUS_Y      294
#define STATUS_W      220
#define STATUS_H       24
#define STATUS_TEXT_X   6
#define STATUS_TEXT_Y1 296
#define STATUS_TEXT_Y2 306
#define STATUS_LEN     40       /* text buffer size                      */

#define NOTICE_X       20
#define NOTICE_Y      230
#define NOTICE_W      280
#define NOTICE_H       24
#define NOTICE_TEXT_Y 236
#define NOTICE_LEN     40       /* text buffer size                      */
#define NOTICE_MS    1500       /* how long a short notice stays         */
#define NOTICE_LONG_MS 3000
#define NOTICE_SAVED  "SETTINGS SAVED"
#define NOTICE_DISCARDED "CHANGES DISCARDED"
#define NOTICE_LIVE   "KEPT FOR NOW, NOT SAVED"
#define NOTICE_NOCARD "NO SD CARD: NOT SAVED"
#define NOTICE_FOLLOW "FOLLOWING: %s"
#define NOTICE_UNFOLLOW "FREE LOOK"
#define NOTICE_NOBODY "NOTHING TO FOLLOW"
#define NOTICE_THEME  "THEME: %s"
#define NOTICE_ZOOM   "ZOOM %d%%"
#define NOTICE_ZOOM_MAX "ZOOM %d%%: AS CLOSE AS IT GOES"
#define NOTICE_ZOOM_MIN "ZOOM %d%%: AS FAR AS IT GOES"
#define NOTICE_ZOOM_RESET "ZOOM 100% FOR EDITING"
#define NOTICE_WEATHER "WEATHER: %s"
#define NOTICE_SEASON  "SEASON: %s"
#define NOTICE_NO_VISITORS "VISITORS ARE OFF (F1)"
#define NOTICE_THEMES_SAVED "THEMES SAVED: OCEANTHM.TXT"
#define NOTICE_LOADED "LOADED FROM THE SD CARD"
#define NOTICE_NOFILE "NOTHING SAVED ON THE CARD"

/* ------------------------------------------------------------------ */
/*  Screen snapshot (F5): a 24-bit BMP of the screen in the SD card's   */
/*  root folder, OCEA0001.BMP, OCEA0002.BMP and so on                   */
/* ------------------------------------------------------------------ */
#define SNAP_NAME_FORMAT    "OCEA%04d.BMP"
#define SNAP_NAME_LEN        24
#define SNAP_NUMBER_MAX    9999
#define SNAP_NAME_TRIES       3     /* names tried before giving up      */
#define SNAP_ROWS_PER_WRITE   8     /* picture rows in one file write    */
#define BMP_HEADER_BYTES     54     /* file header 14 + picture header 40 */
#define BMP_PIXELS_PER_METRE 2835   /* 72 dots an inch                   */
#define NOTICE_SNAP_OK      "SNAPSHOT SAVED: %s"
#define NOTICE_SNAP_FAILED  "SNAPSHOT FAILED, SD CARD?"

/* ------------------------------------------------------------------ */
/*  Confirm box: shown when ESC on the splash asks to leave for the    */
/*  UF2 Loader menu; only Y leaves                                      */
/* ------------------------------------------------------------------ */
#define CONFIRM_X        40
#define CONFIRM_Y       120
#define CONFIRM_W       240
#define CONFIRM_H        56
#define CONFIRM_TITLE_Y (CONFIRM_Y + 12)
#define CONFIRM_HELP_Y  (CONFIRM_Y + 32)
#define CONFIRM_TITLE         "LEAVE THE PROGRAM?"
#define CONFIRM_HELP          "Y: YES   ANY OTHER KEY: STAY"

/* ------------------------------------------------------------------ */
/*  Splash panel: lines are centred in the panel                        */
/* ------------------------------------------------------------------ */
#define SPLASH_X       10
#define SPLASH_Y       52
#define SPLASH_W      300
#define SPLASH_H      250
#define SPLASH_LINE_Y0 60
#define SPLASH_LINE_PITCH 12

typedef struct {
    const char *text;
    uint16_t    col;
} TextLine;

#define SPLASH_LINE_COUNT 20
static const TextLine SPLASH_LINES[SPLASH_LINE_COUNT] = {
    { "PICOCALC OCEAN",                 COL_CYAN   },
    { VERSION,                          COL_CYAN   },
    { "BY THOMAS DZUBIN, OCEAN REWORK", COL_WHITE  },
    { "",                               COL_WHITE  },
    { "ARROWS: LOOK AROUND",            COL_WHITE  },
    { "F: FEED     SPACE: TAP",         COL_WHITE  },
    { "C: FOLLOW A FISH  X: STOP",      COL_WHITE  },
    { "+ / -  OR Z / SHIFT-Z: ZOOM",    COL_WHITE  },
    { "N: TIME OF DAY  W: WEATHER",     COL_WHITE  },
    { "T: THEME  K: SAVE THEMES TO SD", COL_WHITE  },
    { "E: EDIT THE SEA FLOOR",          COL_WHITE  },
    { "F1 LIFE  F2 SOUND",              COL_WHITE  },
    { "F3 SEA FLOOR  F4 WORLD",         COL_WHITE  },
    { "F5: SNAPSHOT",                   COL_WHITE  },
    { "ESC: BACK TO THE LOADER",        COL_WHITE  },
    { "",                               COL_WHITE  },
    { "L: LOAD SETTINGS, LAYOUT,",      COL_CYAN   },
    { "   ART, THEMES AND LIFE FROM SD", COL_CYAN  },
    { "",                               COL_WHITE  },
    { "ANY OTHER KEY TO START",         COL_YELLOW }
};

/* ------------------------------------------------------------------ */
/*  Settings: one row for each kind of thing, with a count and a        */
/*  detail level. A row may have no count or no detail (its max is 0).  */
/*  A detail level runs from 1 up to detail_max. Add a row here (and    */
/*  its ROW_ number) when a new kind of thing is built.                 */
/* ------------------------------------------------------------------ */
enum {
    /* F1: sea life */
    ROW_SARDINE, ROW_CHROMIS, ROW_CLOWN, ROW_BTANG, ROW_YTANG, ROW_ANGEL,
    ROW_BUTTERFLY, ROW_PARROT, ROW_GROUPER, ROW_PUFFER, ROW_SHARK,
    ROW_LION, ROW_IDOL, ROW_BARRACUDA, ROW_TRIGGER, ROW_GRAMMA, ROW_MANDARIN,
    ROW_HAWK, ROW_WRASSE, ROW_LANTERN, ROW_ANGLER, ROW_SIPHON, ROW_VISITORS,
    ROW_JELLY, ROW_SEAHORSE, ROW_EEL, ROW_TURTLE, ROW_CRAB, ROW_BLENNY,
    ROW_SNAILS, ROW_SHRIMP,
    /* F3: the sea floor */
    ROW_KELP, ROW_SEAGRASS, ROW_FAN, ROW_ANEMONE, ROW_BRAIN, ROW_BRANCH,
    ROW_ROCKS, ROW_WRECK, ROW_CAVES, ROW_VENTS, ROW_BUBBLES,
    /* F4: the world */
    ROW_CURRENT, ROW_DAY, ROW_WEATHER, ROW_SEASON, ROW_SPAWNING, ROW_THEME,
    ROW_POWER, ROW_MOTION, ROW_LIFE, ROW_SNOW, ROW_WAVES, ROW_ART, ROW_TILE,
    ROW_CORE2, ROW_STATUS, ROW_BATTERY,
    /* F2: sounds */
    ROW_SND_PLOPS, ROW_SND_SURF, ROW_SND_SWISH, ROW_SND_SNAP, ROW_SND_WHALE,
    ROW_COUNT
};

#define SARDINE_MAX     38      /* most of each kind of fish             */
#define CHROMIS_MAX     20
#define CLOWN_MAX        7
#define BTANG_MAX        7
#define YTANG_MAX        7
#define ANGEL_MAX        5
#define BUTTERFLY_MAX    7
#define PARROT_MAX       5
#define GROUPER_MAX      4
#define PUFFER_MAX       5
#define SHARK_MAX        3
#define LION_MAX         4
#define IDOL_MAX         5
#define BARRACUDA_MAX    4
#define TRIGGER_MAX      4
#define WRASSE_SEE     220          /* a cleaner wrasse sees big fish this far */
#define GRAMMA_MAX       6
#define MANDARIN_MAX     4
#define HAWK_MAX         4
#define WRASSE_MAX       5
#define LANTERN_MAX     24
#define ANGLER_MAX       2
#define JELLY_MAX        4
#define SEAHORSE_MAX     3
#define EEL_MAX          2
#define TURTLE_MAX       2
#define CRAB_MAX         6
#define BLENNY_MAX       6
#define SNAILS_MAX       8
#define SHRIMP_MAX       8
#define KELP_MAX        14      /* most of each kind on the sea floor    */
#define SEAGRASS_MAX    16
#define FAN_MAX          6
#define ANEMONE_MAX      6
#define BRAIN_MAX        8
#define BRANCH_MAX       8
#define ROCKS_MAX       13
#define WRECK_MAX        2
#define VENTS_MAX        4
#define CAVE_MAX         5

/* the weather: CLEAR always, AUTO changes by itself now and then, or held
 * at RAIN or STORM */
#define WEATHER_MODES    4
enum { WX_CLEAR, WX_AUTO, WX_RAIN, WX_STORM };
static const char *const WEATHER_NAMES[WEATHER_MODES] = {
    "CLEAR", "AUTO", "RAIN", "STORM"
};
/* the seasons: OFF, AUTO turns with the days, or held at one of them */
#define SEASON_MODES     6
enum { SEASON_OFF, SEASON_AUTO, SEASON_SPRING, SEASON_SUMMER, SEASON_AUTUMN,
       SEASON_WINTER };
static const char *const SEASON_NAMES[SEASON_MODES] = {
    "OFF", "AUTO", "SPRING", "SUMMER", "AUTUMN", "WINTER"
};
#define SEASON_DAYS      7          /* days in each season with AUTO       */
/* coral spawning: never, on full-moon nights, or every night */
#define SPAWN_MODES      3
enum { SPAWN_OFF, SPAWN_FULL_MOON, SPAWN_NIGHTLY };
static const char *const SPAWN_NAMES[SPAWN_MODES] = {
    "OFF", "FULL MOON", "NIGHTLY"
};
/* power: FULL speed, SAVER caps the frame rate, AUTO saves on battery */
#define POWER_MODES      3
enum { POWER_FULL, POWER_SAVER, POWER_AUTO };
static const char *const POWER_NAMES[POWER_MODES] = {
    "FULL", "SAVER", "AUTO"
};
#define SAVER_FRAME_MS  66          /* about 15 frames a second           */
/* motion: FULL, or CALM (no lightning flashes, gentler waves) */
static const char *const MOTION_NAMES[2] = { "FULL", "CALM" };
#define SIPHON_MAX       4          /* glowing siphonophores, deep down    */
#define SPAWN_SPECKS    90          /* coral spawn specks at once          */
#define SPAWN_ODDS      20          /* a free speck starts 1 tick in this  */
#define SPECK_RISE_MIN  40          /* rising speed, 1/256 px a tick       */
#define SPECK_RISE_MAX 110
#define SPECK_LIFE    1500          /* ticks a speck lasts                 */
#define SIPHON_BEADS    10          /* beads in a siphonophore's chain     */
#define VISIT_GAP_MIN   40          /* seconds between big visitors        */
#define VISIT_GAP_MAX  120
#define SQUID_GAP_MIN   90          /* and between giant squid             */
#define SQUID_GAP_MAX  240
#define WHALEFALL_X   (TRENCH_X0 + TRENCH_SLOPE + 32)  /* the skeleton     */
#define THEMES_MAX       8          /* built-in themes and the user's (theme.c) */
#define THEMES_BUILTIN   5
#define THEME_NAME_MAX  12
#define THEME_SETS_MAX   8          /* settings a theme may set             */
#define THEME_FILE      "OCEANTHM.TXT"
#define THEME_FILE_MAX  4096

/* how a row's count is shown: a number, OFF or ON, or a name from a list */
#define SHOW_NUMBER      0
#define SHOW_ONOFF       1
#define SHOW_NAMES       2
#define SHOW_THEME       3          /* a theme's name (theme.c)           */

#define ART_SHAPES            0
#define ART_SPRITES           1
#define ART_PIXEL             2
static const char *const ART_NAMES[3] = { "SHAPES", "SPRITES", "PIXEL" };
static const char *const TILE_NAMES[2] = { "16 PX", "32 PX" };

typedef struct {
    const char *label;          /* at most 13 characters                 */
    uint8_t count_max, count_step, count_def;
    uint8_t detail_max, detail_def;
    uint8_t show;               /* SHOW_...                               */
    const char *const *names;   /* for SHOW_NAMES                         */
} SettingRow;

static const SettingRow SETTING_ROWS[ROW_COUNT] = {
    /* label           max            step def  dmax ddef show */
    { "SARDINES",     SARDINE_MAX,    2, 16,   3,   3, SHOW_NUMBER, 0 },
    { "CHROMIS",      CHROMIS_MAX,    2, 10,   3,   3, SHOW_NUMBER, 0 },
    { "CLOWNFISH",    CLOWN_MAX,      1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "BLUE TANG",    BTANG_MAX,      1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "YELLOW TANG",  YTANG_MAX,      1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "ANGELFISH",    ANGEL_MAX,      1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "BUTTERFLY",    BUTTERFLY_MAX,  1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "PARROTFISH",   PARROT_MAX,     1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "GROUPER",      GROUPER_MAX,    1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "PUFFERFISH",   PUFFER_MAX,     1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "REEF SHARKS",  SHARK_MAX,      1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "LIONFISH",     LION_MAX,       1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "MOORISH IDOLS",IDOL_MAX,       1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "BARRACUDA",    BARRACUDA_MAX,  1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "TRIGGERFISH",  TRIGGER_MAX,    1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "ROYAL GRAMMA", GRAMMA_MAX,     1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "MANDARINFISH", MANDARIN_MAX,   1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "HAWKFISH",     HAWK_MAX,       1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "CLEANER WRASSE",WRASSE_MAX,    1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "LANTERNFISH",  LANTERN_MAX,    2, 14,   3,   3, SHOW_NUMBER, 0 },
    { "ANGLERFISH",   ANGLER_MAX,     1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "SIPHONOPHORES",SIPHON_MAX,     1,  2,   0,   0, SHOW_NUMBER, 0 },
    { "VISITORS",      1,             1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "JELLYFISH",    JELLY_MAX,      1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "SEAHORSES",    SEAHORSE_MAX,   1,  2,   3,   3, SHOW_NUMBER, 0 },
    { "MORAY EELS",   EEL_MAX,        1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "SEA TURTLES",  TURTLE_MAX,     1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "HERMIT CRABS", CRAB_MAX,       1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "BLENNIES",     BLENNY_MAX,     1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "SNAILS",       SNAILS_MAX,     1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "SHRIMP",       SHRIMP_MAX,     1,  3,   3,   3, SHOW_NUMBER, 0 },
    /* the sea floor */
    { "KELP",         KELP_MAX,       1,  8,   3,   2, SHOW_NUMBER, 0 },
    { "SEAGRASS",     SEAGRASS_MAX,   1, 10,   3,   3, SHOW_NUMBER, 0 },
    { "SEA FANS",     FAN_MAX,        1,  4,   3,   3, SHOW_NUMBER, 0 },
    { "ANEMONES",     ANEMONE_MAX,    1,  3,   3,   3, SHOW_NUMBER, 0 },
    { "BRAIN CORAL",  BRAIN_MAX,      1,  4,   3,   3, SHOW_NUMBER, 0 },
    { "BRANCH CORAL", BRANCH_MAX,     1,  5,   3,   3, SHOW_NUMBER, 0 },
    { "ROCKS",        ROCKS_MAX,      1,  8,   3,   3, SHOW_NUMBER, 0 },
    { "SHIPWRECK",    WRECK_MAX,      1,  1,   3,   3, SHOW_NUMBER, 0 },
    { "CAVES",        CAVE_MAX,       1,  4,   3,   3, SHOW_NUMBER, 0 },
    { "VENTS",        VENTS_MAX,      1,  2,   2,   2, SHOW_NUMBER, 0 },
    { "BUBBLES",      96,             8, 32,   3,   3, SHOW_NUMBER, 0 },
    /* the world */
    { "CURRENT",       4,  1,  3,   0,   0, SHOW_NUMBER, 0 },
    { "DAY LENGTH",    DAY_LENGTHS - 1, 1, 2, 0, 0, SHOW_NAMES, DAY_NAMES },
    { "WEATHER",       WEATHER_MODES - 1, 1, 1, 0, 0, SHOW_NAMES, WEATHER_NAMES },
    { "SEASONS",       SEASON_MODES - 1, 1, 1, 0, 0, SHOW_NAMES, SEASON_NAMES },
    { "CORAL SPAWNING",SPAWN_MODES - 1, 1, 1, 0, 0, SHOW_NAMES, SPAWN_NAMES },
    { "THEME",         THEMES_MAX - 1, 1, 0, 0, 0, SHOW_THEME, 0 },
    { "POWER",         POWER_MODES - 1, 1, 0, 0, 0, SHOW_NAMES, POWER_NAMES },
    { "MOTION",        1,  1,  0,   0,   0, SHOW_NAMES, MOTION_NAMES },
    { "LIFE MODE",     1,  1,  0,   0,   0, SHOW_ONOFF, 0 },
    { "MARINE SNOW",  MOTES_MAX, 8, 24, 2,   2, SHOW_NUMBER, 0 },
    { "WAVES",         1,  1,  1,   2,   2, SHOW_ONOFF, 0 },
    { "ART STYLE",     2,  1,  2,   0,   0, SHOW_NAMES, ART_NAMES },
    { "TILE SIZE",     1,  1,  0,   0,   0, SHOW_NAMES, TILE_NAMES },
    { "SECOND CORE",   1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "STATUS BOX",    1,  1,  0,   0,   0, SHOW_ONOFF, 0 },
    { "BATTERY",       1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    /* the sounds (on the F2 screen): on or off */
    { "VENT BUBBLES",  1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "OCEAN SURF",    1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "CURRENT SWISH", 1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "SHRIMP SNAPS",  1,  1,  1,   0,   0, SHOW_ONOFF, 0 },
    { "WHALE SONG",    1,  1,  1,   0,   0, SHOW_ONOFF, 0 }
};

/* ------------------------------------------------------------------ */
/*  Fish. Each kind has a row of the settings (count and detail), and   */
/*  a block of slots in the fish pool: the first n slots of a kind are  */
/*  the fish that are in the sea. Detail 1 is a plain body and tail,    */
/*  detail 2 adds fins, an eye and a wagging tail, detail 3 adds the    */
/*  markings and a lighter belly. All lengths are pixels; speeds are    */
/*  1/256 pixel per tick (a tick is TICK_US).                           */
/* ------------------------------------------------------------------ */
#define SPECIES_COUNT   21
enum { SP_SARDINE, SP_CHROMIS, SP_CLOWN, SP_BTANG, SP_YTANG, SP_ANGEL,
       SP_BUTTERFLY, SP_PARROT, SP_GROUPER, SP_PUFFER, SP_SHARK,
       SP_LION, SP_IDOL, SP_BARRACUDA, SP_TRIGGER, SP_LANTERN, SP_ANGLER,
       SP_GRAMMA, SP_MANDARIN, SP_HAWK, SP_WRASSE };
#define FISH_MAX   (SARDINE_MAX + CHROMIS_MAX + CLOWN_MAX + BTANG_MAX + \
                    YTANG_MAX + ANGEL_MAX + BUTTERFLY_MAX + PARROT_MAX + \
                    GROUPER_MAX + PUFFER_MAX + SHARK_MAX + LION_MAX + \
                    IDOL_MAX + BARRACUDA_MAX + TRIGGER_MAX + LANTERN_MAX + \
                    ANGLER_MAX + GRAMMA_MAX + MANDARIN_MAX + HAWK_MAX + \
                    WRASSE_MAX)
static const uint8_t FISH_SLOTS[SPECIES_COUNT] = {
    SARDINE_MAX, CHROMIS_MAX, CLOWN_MAX, BTANG_MAX, YTANG_MAX, ANGEL_MAX,
    BUTTERFLY_MAX, PARROT_MAX, GROUPER_MAX, PUFFER_MAX, SHARK_MAX,
    LION_MAX, IDOL_MAX, BARRACUDA_MAX, TRIGGER_MAX, LANTERN_MAX, ANGLER_MAX,
    GRAMMA_MAX, MANDARIN_MAX, HAWK_MAX, WRASSE_MAX
};
static const uint8_t FISH_ROW[SPECIES_COUNT] = {
    ROW_SARDINE, ROW_CHROMIS, ROW_CLOWN, ROW_BTANG, ROW_YTANG, ROW_ANGEL,
    ROW_BUTTERFLY, ROW_PARROT, ROW_GROUPER, ROW_PUFFER, ROW_SHARK,
    ROW_LION, ROW_IDOL, ROW_BARRACUDA, ROW_TRIGGER, ROW_LANTERN, ROW_ANGLER,
    ROW_GRAMMA, ROW_MANDARIN, ROW_HAWK, ROW_WRASSE
};
static const char *const SPECIES_NAME[SPECIES_COUNT] = {
    "SARDINE", "CHROMIS", "CLOWNFISH", "BLUE TANG", "YELLOW TANG",
    "ANGELFISH", "BUTTERFLYFISH", "PARROTFISH", "GROUPER", "PUFFERFISH",
    "REEF SHARK", "LIONFISH", "MOORISH IDOL", "BARRACUDA", "TRIGGERFISH",
    "LANTERNFISH", "ANGLERFISH", "ROYAL GRAMMA", "MANDARINFISH",
    "FLAME HAWKFISH", "CLEANER WRASSE"
};

/* markings, drawn at detail 3 */
enum { MK_NONE, MK_SARDINE, MK_CHROMIS, MK_CLOWN, MK_BTANG, MK_YTANG,
       MK_ANGEL, MK_FRENCH, MK_BUTTERFLY, MK_PARROT, MK_SPOTS, MK_PUFFER,
       MK_SHARK, MK_LION, MK_IDOL, MK_BARRACUDA, MK_TRIGGER, MK_LANTERN,
       MK_ANGLER, MK_GRAMMA, MK_MANDARIN, MK_HAWK, MK_WRASSE };
/* tails and top fins */
enum { TAIL_FAN, TAIL_FORK, TAIL_CRESCENT };
enum { FIN_LONG, FIN_DORSAL, FIN_SPINES, FIN_BANNER };

typedef struct {
    uint8_t rx, ry;             /* body half length and half height        */
    uint8_t tail_len, tail_half;/* tail length, half height at its tip     */
    uint8_t fin_top, fin_bottom;/* fin heights (0: none)                   */
    uint8_t fin_swept;          /* 1: the fins are tallest at the back     */
    uint8_t eye_back;           /* eye this far behind the nose            */
    uint8_t eye_up;             /* and this far above the centre line      */
    uint8_t eye_size;           /* 1 or 2 pixels                           */
    uint8_t school;             /* 1: swims in a school round a leader     */
    uint8_t tail_kind, fin_kind;
    int16_t speed_min, speed_max;
    int16_t y_min, y_max;       /* depths the centre may have              */
    uint16_t mature_min;        /* life mode: minutes to grow up           */
    uint16_t life_min;          /* and how long it lives, about            */
    uint8_t deep;               /* 1: lives only in the trench             */
} SpeciesDef;

static const SpeciesDef SPECIES[SPECIES_COUNT] = {
    /* sardine: small, silver, a big school high in the water */
    { 8, 2,  5, 3,  1, 1, 0,  2, 0, 1,  1, TAIL_FORK, FIN_LONG,
      200, 420,  60, 330,  30, 360 },
    /* chromis: small blue-green, a school down over the reef */
    { 6, 4,  5, 3,  3, 2, 0,  2, 1, 1,  1, TAIL_FORK, FIN_LONG,
      120, 320, 380, 570,  30, 360 },
    /* clownfish: stays round its anemone */
    { 7, 4,  4, 4,  3, 2, 0,  2, 1, 2,  0, TAIL_FAN, FIN_LONG,
       60, 180, 420, 595,  40, 600 },
    /* blue tang */
    { 9, 6,  5, 5,  3, 3, 0,  3, 2, 2,  0, TAIL_FORK, FIN_LONG,
       90, 260, 250, 560,  45, 720 },
    /* yellow tang: tall and round, a pointed snout */
    { 7, 7,  4, 4,  5, 5, 0,  3, 2, 2,  0, TAIL_FAN, FIN_LONG,
       80, 240, 300, 570,  45, 720 },
    /* angelfish: tall swept fins, slow and stately */
    { 8, 8,  5, 5,  8, 7, 1,  3, 2, 2,  0, TAIL_FAN, FIN_LONG,
       60, 200, 300, 570,  60, 900 },
    /* butterflyfish: round, near the reef */
    { 7, 6,  4, 4,  4, 3, 0,  2, 1, 2,  0, TAIL_FAN, FIN_LONG,
       70, 220, 380, 580,  45, 720 },
    /* parrotfish: long, low over the reef, a beak */
    { 12, 5,  6, 5,  2, 2, 0,  3, 1, 2,  0, TAIL_FAN, FIN_LONG,
       80, 240, 450, 590,  60, 900 },
    /* grouper: big and slow, near the bottom, often still */
    { 16, 7,  7, 6,  4, 3, 0,  4, 2, 2,  0, TAIL_FAN, FIN_LONG,
        0, 140, 480, 590,  90, 1440 },
    /* pufferfish: slow, puffs up when startled */
    { 9, 6,  3, 3,  1, 1, 0,  3, 2, 2,  0, TAIL_FAN, FIN_LONG,
       40, 140, 350, 585,  60, 900 },
    /* reef shark: long, cruising, others make room */
    { 30, 6, 14, 9,  9, 3, 0,  5, 1, 1,  0, TAIL_CRESCENT, FIN_DORSAL,
      150, 320, 200, 540, 120, 1800, 0 },
    /* lionfish: slow, hangs near the reef, a crown of striped spines */
    { 9, 6,  5, 5,  10, 5, 0,  3, 2, 2,  0, TAIL_FAN, FIN_SPINES,
       20, 110, 420, 590,  45, 900, 0 },
    /* moorish idol: tall, a long white banner trailing from its back */
    { 7, 8,  4, 4,  9, 7, 0,  2, 2, 2,  0, TAIL_FORK, FIN_BANNER,
       70, 220, 300, 570,  45, 720, 0 },
    /* barracuda: long and silver, quick, in the open water */
    { 22, 3,  7, 5,  3, 2, 0,  4, 1, 1,  0, TAIL_FORK, FIN_LONG,
      120, 380, 120, 470,  60, 1200, 0 },
    /* triggerfish: a picasso pattern, round and busy over the sand */
    { 9, 7,  4, 4,  4, 4, 1,  3, 2, 2,  0, TAIL_FAN, FIN_LONG,
       70, 230, 340, 585,  45, 900, 0 },
    /* lanternfish: a small dark school of the deep, lit with dots */
    { 6, 2,  4, 3,  1, 1, 0,  2, 0, 2,  1, TAIL_FORK, FIN_LONG,
      100, 280, 700, 870,  30, 360, 1 },
    /* anglerfish: round and dark, a glowing lure, waits near the floor */
    { 10, 8,  4, 5,  2, 2, 0,  3, 3, 2,  0, TAIL_FAN, FIN_LONG,
        0,  70, 820, 900,  90, 1800, 1 },
    /* royal gramma: small, purple and yellow, keeps close to the rocks */
    { 6, 3,  3, 3,  2, 2, 0,  2, 1, 1,  0, TAIL_FORK, FIN_LONG,
       40, 160, 500, 595,  30, 480, 0 },
    /* mandarinfish: small and slow, just over the sand */
    { 6, 4,  3, 4,  4, 3, 0,  2, 1, 1,  0, TAIL_FAN, FIN_LONG,
       20,  90, 575, 600,  40, 600, 0 },
    /* flame hawkfish: perches and darts, often quite still */
    { 7, 4,  3, 3,  3, 2, 0,  2, 1, 2,  0, TAIL_FAN, FIN_LONG,
        0, 150, 520, 600,  40, 600, 0 },
    /* cleaner wrasse: slender, visits the big fish */
    { 8, 2,  3, 3,  1, 1, 0,  2, 0, 1,  0, TAIL_FAN, FIN_LONG,
       90, 260, 380, 590,  30, 480, 0 }
};

/* What a fish looks like: colours and markings. A species has one look or
 * a few that the fish of that kind take in turn as they are born. */
typedef struct {
    uint8_t  mark;              /* MK_...                                  */
    uint16_t body, belly, fin, tail, mark1, mark2;
} FishLook;

#define FISH_LOOKS_MAX   2
static const uint8_t FISH_LOOK_N[SPECIES_COUNT] = { 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 1,
                                                   2, 1, 1, 2, 1, 1, 1, 1, 1, 1 };
static const FishLook FISH_LOOK[SPECIES_COUNT][FISH_LOOKS_MAX] = {
    /* sardine: silver, a dark blue back, a row of dark spots */
    { { MK_SARDINE, PIX(185, 200, 215), PIX(240, 245, 250), PIX(150, 170, 190),
        PIX(150, 170, 190), PIX( 50,  80, 140), PIX( 30,  40,  70) } },
    /* chromis: blue-green, a pale belly */
    { { MK_CHROMIS, PIX( 70, 205, 195), PIX(175, 245, 235), PIX( 50, 170, 175),
        PIX( 50, 170, 175), PIX(120, 225, 245), PIX(120, 225, 245) } },
    /* clownfish: orange, three white bands edged with black */
    { { MK_CLOWN, PIX(255, 120,  20), PIX(255, 160,  70), PIX(255, 110,  15),
        PIX(255, 110,  15), PIX(250, 250, 250), PIX( 20,  20,  20) } },
    /* blue tang: royal blue, a black palette mark, a yellow tail */
    { { MK_BTANG, PIX( 35,  95, 235), PIX( 80, 145, 250), PIX( 25,  60, 175),
        PIX(255, 220,  40), PIX( 15,  15,  45), PIX(255, 220,  40) } },
    /* yellow tang: bright yellow, a white spine by the tail */
    { { MK_YTANG, PIX(255, 230,  30), PIX(255, 245, 140), PIX(250, 210,  20),
        PIX(250, 210,  20), PIX(255, 255, 255), PIX(255, 255, 255) } },
    /* angelfish: the queen (blue-green, yellow tail, blue crown), and the
     * french (black with gold-edged scales) */
    { { MK_ANGEL, PIX( 70, 175, 205), PIX(255, 220,  60), PIX( 40, 110, 205),
        PIX(255, 220,  40), PIX( 30,  60, 205), PIX(255, 220,  40) },
      { MK_FRENCH, PIX( 40,  40,  50), PIX( 60,  60,  70), PIX( 30,  30,  40),
        PIX( 30,  30,  40), PIX(255, 215,  60), PIX(255, 215,  60) } },
    /* butterflyfish: white with yellow and a black eye band; all yellow */
    { { MK_BUTTERFLY, PIX(245, 240, 220), PIX(255, 255, 245), PIX(255, 210,  40),
        PIX(255, 210,  40), PIX( 25,  25,  25), PIX(255, 210,  40) },
      { MK_BUTTERFLY, PIX(255, 205,  40), PIX(255, 235, 140), PIX(250, 180,  30),
        PIX(250, 180,  30), PIX( 25,  25,  25), PIX(255, 120,  40) } },
    /* parrotfish: sea green with pink, or pink with green */
    { { MK_PARROT, PIX( 60, 200, 160), PIX(150, 235, 200), PIX(230, 100, 180),
        PIX(230, 100, 180), PIX(240, 120, 190), PIX(250, 240, 200) },
      { MK_PARROT, PIX(240, 110, 160), PIX(255, 180, 210), PIX( 80, 200, 190),
        PIX( 80, 200, 190), PIX( 90, 210, 200), PIX(250, 240, 200) } },
    /* grouper: brown with dark spots, or coral red with blue spots */
    { { MK_SPOTS, PIX(135, 100,  70), PIX(185, 155, 115), PIX(110,  80,  55),
        PIX(110,  80,  55), PIX( 70,  50,  35), PIX( 70,  50,  35) },
      { MK_SPOTS, PIX(215,  75,  60), PIX(240, 140, 120), PIX(180,  55,  45),
        PIX(180,  55,  45), PIX(110, 200, 255), PIX(110, 200, 255) } },
    /* pufferfish: tan with dark spots, or grey with white spots */
    { { MK_PUFFER, PIX(205, 185, 125), PIX(245, 240, 225), PIX(185, 165, 105),
        PIX(185, 165, 105), PIX( 65,  55,  35), PIX(245, 240, 225) },
      { MK_PUFFER, PIX(115, 125, 135), PIX(235, 235, 235), PIX( 95, 105, 115),
        PIX( 95, 105, 115), PIX(245, 245, 245), PIX(235, 235, 235) } },
    /* reef shark: grey above, white below, black fin tips */
    { { MK_SHARK, PIX(115, 130, 145), PIX(228, 232, 236), PIX(100, 112, 126),
        PIX(100, 112, 126), PIX( 30,  35,  45), PIX( 80,  92, 105) } },
    /* lionfish: white with maroon bands, or cream with brown */
    { { MK_LION, PIX(245, 230, 220), PIX(255, 245, 240), PIX(235, 205, 195),
        PIX(235, 205, 195), PIX(170,  40,  40), PIX(120,  20,  25) },
      { MK_LION, PIX(240, 225, 190), PIX(255, 245, 225), PIX(225, 200, 160),
        PIX(225, 200, 160), PIX(120,  70,  35), PIX( 80,  45,  25) } },
    /* moorish idol: white with two black bands and a yellow back */
    { { MK_IDOL, PIX(245, 245, 240), PIX(255, 255, 250), PIX( 30,  30,  30),
        PIX( 30,  30,  30), PIX( 25,  25,  25), PIX(255, 215,  40) } },
    /* barracuda: silver, a dark back, dark bars */
    { { MK_BARRACUDA, PIX(185, 195, 205), PIX(235, 240, 245), PIX(120, 135, 150),
        PIX(120, 135, 150), PIX( 70,  85, 100), PIX( 40,  45,  55) } },
    /* triggerfish: picasso (sand with blue and black lines), or a blue one */
    { { MK_TRIGGER, PIX(225, 210, 175), PIX(245, 240, 220), PIX(190, 170, 130),
        PIX(190, 170, 130), PIX( 40,  80, 190), PIX( 25,  25,  30) },
      { MK_TRIGGER, PIX( 70, 110, 200), PIX(140, 175, 235), PIX( 45,  80, 170),
        PIX( 45,  80, 170), PIX(255, 220,  60), PIX( 20,  25,  45) } },
    /* lanternfish: dark blue-grey with a silver belly (the dots glow) */
    { { MK_LANTERN, PIX( 50,  60,  85), PIX(150, 165, 185), PIX( 40,  50,  70),
        PIX( 40,  50,  70), PIX(120, 255, 240), PIX( 60, 170, 255) } },
    /* anglerfish: dark brown, pale teeth, a glowing lure */
    { { MK_ANGLER, PIX( 75,  55,  45), PIX(105,  80,  65), PIX( 60,  45,  38),
        PIX( 60,  45,  38), PIX(240, 235, 220), PIX(120, 255, 220) } },
    /* royal gramma: purple in front, yellow behind */
    { { MK_GRAMMA, PIX(150,  60, 200), PIX(185, 105, 230), PIX(120,  40, 170),
        PIX(255, 215,  40), PIX(255, 215,  40), PIX( 20,  15,  30) } },
    /* mandarinfish: orange with blue and green bands */
    { { MK_MANDARIN, PIX(255, 125,  30), PIX(255, 160,  70), PIX(255, 150,  60),
        PIX(255, 150,  60), PIX( 40, 110, 230), PIX( 60, 200, 150) } },
    /* flame hawkfish: red, a black line under the dorsal */
    { { MK_HAWK, PIX(235,  35,  40), PIX(255,  95,  85), PIX(195,  25,  35),
        PIX(195,  25,  35), PIX( 25,  10,  15), PIX(255, 235, 235) } },
    /* cleaner wrasse: white and blue, a black stripe */
    { { MK_WRASSE, PIX(235, 240, 250), PIX(245, 248, 255), PIX( 60, 150, 245),
        PIX( 30,  90, 220), PIX( 15,  15,  30), PIX( 60, 150, 245) } }
};
#define COL_LURE_STALK      PIX( 90,  70,  55)
#define COL_BANNER          PIX(250, 250, 245)
#define LURE_GLOW_A         PIX(150, 255, 230)
#define LURE_GLOW_B         PIX( 60, 200, 255)
#define FISH_PAUSE_BELOW   40   /* a plan slower than this is a stop      */
#define COL_FISH_EYE        PIX( 10,  10,  25)
#define COL_FISH_EYE_WHITE  PIX(250, 250, 250)
#define COL_SPINE           PIX( 60,  50,  30)

/* tail wag: four poses a cycle, the tip's sideways shift in pixels */
static const int8_t FISH_WAG[4] = { -2, 0, 2, 0 };
#define FISH_WAG_MAX        2
#define FISH_TAIL_BASE     14   /* tail phase (256 a cycle) added a tick  */
#define FISH_TAIL_SHIFT     5   /* plus speed >> this                     */
#define FISH_MARGIN         2   /* extra pixels in a fish's redraw box    */

/* sizes: life mode grows a fish from small to full size */
#define FISH_STAGES         3
static const uint8_t FISH_STAGE_PCT[FISH_STAGES] = { 55, 78, 100 };

/* swimming */
#define FISH_TURN_TICKS    14   /* a turn: thin to nothing, then wide     */
#define FISH_ACC           24   /* speed change a tick                    */
#define FISH_VY_MAX        64   /* up or down speed limit                 */
#define FISH_VACC           6   /* up or down speed change a tick         */
#define FISH_TIMER_MIN     60   /* ticks between new plans                */
#define FISH_TIMER_MAX    240
#define FISH_REVERSE_ODDS   4   /* one plan in this many is a turn        */
#define FISH_BURST_ODDS     6   /* one plan in this many is a burst       */
#define FISH_BURST_PCT    170   /* a burst's speed, percent of the fastest */
#define FISH_BURST_MIN     75   /* ticks a burst lasts (2.5 to 5 seconds) */
#define FISH_BURST_MAX    150
#define FISH_DEPTH_RANGE   90   /* a new depth is within this of now      */
#define FISH_NIGHT_BAND    45   /* at night they rest this close above their
                                 * lowest depth ...                       */
#define FISH_NIGHT_PCT     35   /* ... at this share of their speed        */
#define FISH_SEEK_PCT     130   /* chasing food, percent of the fastest    */
#define FISH_FLEE_TICKS    60   /* a startled fish flees this long         */
#define FISH_FLEE_PCT     200
#define FISH_STARTLE_R    260   /* a tap startles fish this close to the
                                 * middle of the view                      */
#define SHARK_SCARE_R      70   /* fish this close to a shark flee         */
#define SPLIT_SEE         150   /* a school watches a shark this close     */
#define SPLIT_R            70   /* and its fish keep this far from it      */
#define CLOWN_HOME_R       26   /* a clownfish stays this close to home    */

/* pufferfish: puffs up over PUFF_GROW ticks, stays, then goes down */
#define PUFF_GROW          12
#define PUFF_HOLD         120
#define PUFF_SHRINK        60
#define PUFF_STAGES         4   /* pictures kept of it puffing            */

/* a school: each fish heads for a place round a leader nobody sees */
#define FISH_PULL          24   /* speed (1/256 pixel) per pixel away     */
#define FISH_PULL_MAX     300   /* most speed added to catch up           */
#define FISH_VMAX         800   /* a school's fastest swim (a burst)      */
#define FISH_FLIP_MIN      40   /* faces the way it swims above this      */
#define FISH_SWIM_X         6   /* a place drifts this far sideways       */
#define FISH_SWIM_Y         5   /* and up and down                        */
#define SCHOOL_PLACES      40
static const int8_t SCHOOL_OFF[SCHOOL_PLACES][2] = {
    {   0,   0 }, { -12,  -6 }, { -12,   7 }, {  12,  -7 },
    {  12,   6 }, { -26,   1 }, {  26,  -2 }, {   0, -15 },
    {   1,  14 }, { -20, -15 }, { -21,  14 }, {  21, -14 },
    {  20,  13 }, { -34,  -7 }, {  34,   6 }, {  -6, -22 },
    {   7,  21 }, { -30, -20 }, { -31,  19 }, {  31, -21 },
    {  30,  19 }, { -16,   0 }, {  16,   2 }, {  -3,   4 },
    { -44,   3 }, {  44,  -3 }, { -40, -12 }, {  40,  12 },
    { -52,  -6 }, {  52,   5 }, { -14,  26 }, {  15, -26 },
    { -48,  16 }, {  48, -15 }, { -25,  27 }, {  26, -28 },
    { -10, -28 }, {  10,  28 }, { -48,  -1 }, {  48,   1 }
};

/* ------------------------------------------------------------------ */
/*  Life mode: hunger, growing up, old age, young ones. It is off by    */
/*  default, which keeps the calm ocean where nothing changes. Time     */
/*  counts only while the program runs.                                  */
/* ------------------------------------------------------------------ */
#define LIFE_HUNGER_SECS     28     /* hunger +1 this often (2 hours to the
                                     * top)                                */
#define LIFE_HUNGRY          140    /* hungry from here: slower, paler     */
#define LIFE_STARVING        250    /* from here a fish can die            */
#define LIFE_STARVE_ODDS     600    /* a starving fish dies one second in
                                     * this many                           */
#define LIFE_OLD_ODDS        900    /* past its life, one second in this many */
#define LIFE_BREED_SECS      180    /* a kind tries for a young one this often */
#define LIFE_BREED_HAPPY      55    /* happiness needed                    */
#define LIFE_BREED_ODDS        3    /* and then one try in this many works  */
#define LIFE_HAPPY_START      70
#define LIFE_HAPPY_FEED        4    /* happiness for a pinch of food       */
#define LIFE_SAVE_MINUTES     10    /* saved to the card this often        */
#define LIFE_FILE           "OCEAN.LIF"
#define LIFE_MARK0          'O'
#define LIFE_MARK1          'L'
#define LIFE_VERSION          3
#define SNAIL_EGG_SECS       240    /* a snail lays eggs about this often  */
#define SNAIL_HATCH_SECS     180    /* and they hatch after this           */
#define EGGS_MAX               4
#define COL_EGG          PIX(250, 245, 225)

/* the life box (top left) */
#define LIFEBOX_X         2
#define LIFEBOX_Y         0
#define LIFEBOX_W       150
#define LIFEBOX_H        24
#define LIFEBOX_TEXT_Y    7

/* ------------------------------------------------------------------ */
/*  The sea floor layout: what stands where. It is a list of items, each */
/*  a kind, a place along the world, a variant and a layer. The first n  */
/*  items of each kind are shown (n is the kind's count in the           */
/*  settings). Edit mode (E) adds and removes items; S there saves the   */
/*  list to OCEAN.LAY.                                                   */
/* ------------------------------------------------------------------ */
#define LAYOUT_KINDS     10
enum { LK_KELP, LK_SEAGRASS, LK_FAN, LK_ANEMONE, LK_BRAIN, LK_BRANCH,
       LK_ROCK, LK_WRECK, LK_VENT, LK_CAVE };
static const uint8_t LAYOUT_ROW[LAYOUT_KINDS] = {
    ROW_KELP, ROW_SEAGRASS, ROW_FAN, ROW_ANEMONE, ROW_BRAIN, ROW_BRANCH,
    ROW_ROCKS, ROW_WRECK, ROW_VENTS, ROW_CAVES
};
static const uint8_t LAYOUT_KIND_MAX[LAYOUT_KINDS] = {
    KELP_MAX, SEAGRASS_MAX, FAN_MAX, ANEMONE_MAX, BRAIN_MAX, BRANCH_MAX,
    ROCKS_MAX, WRECK_MAX, VENTS_MAX, CAVE_MAX
};
static const char *const LAYOUT_NAME[LAYOUT_KINDS] = {
    "KELP", "SEAGRASS", "SEA FAN", "ANEMONE", "BRAIN CORAL", "BRANCH CORAL",
    "ROCK", "SHIPWRECK", "VENT", "CAVE"
};
#define LAYOUT_MAX       (KELP_MAX + SEAGRASS_MAX + FAN_MAX + ANEMONE_MAX + \
                          BRAIN_MAX + BRANCH_MAX + ROCKS_MAX + WRECK_MAX + \
                          VENTS_MAX + CAVE_MAX)
#define LAYOUT_FILE      "OCEAN.LAY"
#define LAYOUT_MARK0     'O'
#define LAYOUT_MARK1     'Y'
#define LAYOUT_VERSION    2
#define LAYOUT_VARIANTS   4         /* variants per kind                  */

typedef struct {
    uint8_t kind, variant, layer;
    int16_t x;
} LayoutDef;

/* the layout at the start: kind, variant, layer (0 back, 1 front), x */
#define DEFAULT_LAYOUT_N  76
static const LayoutDef DEFAULT_LAYOUT[DEFAULT_LAYOUT_N] = {
    /* kelp: a forest at each end, a few between */
    { LK_KELP, 0, 0,  130 }, { LK_KELP, 1, 1, 1560 }, { LK_KELP, 2, 0,  210 },
    { LK_KELP, 3, 0, 1640 }, { LK_KELP, 1, 0,  960 }, { LK_KELP, 0, 1,   60 },
    { LK_KELP, 2, 1, 1720 }, { LK_KELP, 3, 0,  700 }, { LK_KELP, 0, 0, 1480 },
    { LK_KELP, 1, 1,  280 }, { LK_KELP, 2, 0, 1820 }, { LK_KELP, 3, 1, 1210 },
    { LK_KELP, 0, 0,  420 }, { LK_KELP, 1, 0, 1380 },
    /* seagrass meadows */
    { LK_SEAGRASS, 0, 1,  860 }, { LK_SEAGRASS, 1, 0,  560 },
    { LK_SEAGRASS, 2, 1, 1300 }, { LK_SEAGRASS, 3, 0,  330 },
    { LK_SEAGRASS, 0, 0, 1050 }, { LK_SEAGRASS, 1, 1, 1600 },
    { LK_SEAGRASS, 2, 0,  760 }, { LK_SEAGRASS, 3, 1,   20 },
    { LK_SEAGRASS, 0, 1, 1880 }, { LK_SEAGRASS, 1, 0, 1150 },
    { LK_SEAGRASS, 2, 0,  480 }, { LK_SEAGRASS, 3, 1, 1440 },
    { LK_SEAGRASS, 0, 0,  620 }, { LK_SEAGRASS, 1, 1,  180 },
    { LK_SEAGRASS, 2, 0, 1760 }, { LK_SEAGRASS, 3, 0,  990 },
    /* sea fans */
    { LK_FAN, 0, 0,  880 }, { LK_FAN, 1, 0, 1270 }, { LK_FAN, 2, 0,  520 },
    { LK_FAN, 3, 0, 1530 }, { LK_FAN, 0, 0,  370 }, { LK_FAN, 1, 0, 1680 },
    /* anemones, homes of the clownfish */
    { LK_ANEMONE, 0, 1,  820 }, { LK_ANEMONE, 1, 1, 1180 },
    { LK_ANEMONE, 2, 1,  600 }, { LK_ANEMONE, 0, 1, 1420 },
    { LK_ANEMONE, 1, 1,  250 }, { LK_ANEMONE, 2, 1, 1790 },
    /* brain coral */
    { LK_BRAIN, 0, 0,  930 }, { LK_BRAIN, 1, 0, 1240 }, { LK_BRAIN, 2, 0,  660 },
    { LK_BRAIN, 3, 0, 1350 }, { LK_BRAIN, 0, 0,  450 }, { LK_BRAIN, 1, 0, 1700 },
    { LK_BRAIN, 2, 0,  100 }, { LK_BRAIN, 3, 0, 1500 },
    /* branching coral */
    { LK_BRANCH, 0, 0,  780 }, { LK_BRANCH, 1, 0, 1020 }, { LK_BRANCH, 2, 0, 1330 },
    { LK_BRANCH, 3, 0,  540 }, { LK_BRANCH, 0, 0, 1590 }, { LK_BRANCH, 1, 0,  300 },
    { LK_BRANCH, 2, 0, 1860 }, { LK_BRANCH, 3, 0,  160 },
    /* rocks */
    { LK_ROCK, 2, 0,  740 }, { LK_ROCK, 1, 0, 1090 }, { LK_ROCK, 0, 0,  580 },
    { LK_ROCK, 2, 0, 1460 }, { LK_ROCK, 0, 0,  990 }, { LK_ROCK, 1, 0,  360 },
    { LK_ROCK, 0, 0, 1660 }, { LK_ROCK, 1, 0,   40 }, { LK_ROCK, 2, 0, 1900 },
    { LK_ROCK, 0, 0,  240 },
    /* the wreck and the vents */
    { LK_WRECK, 0, 0, 1120 }, { LK_WRECK, 1, 0,  400 },
    { LK_VENT, 0, 0,  690 }, { LK_VENT, 1, 0, 1560 }, { LK_VENT, 0, 0,  250 },
    /* caves: rock arches the fish shelter under at night */
    { LK_CAVE, 0, 0,  505 }, { LK_CAVE, 1, 0, 1395 }, { LK_CAVE, 2, 0,  895 }
};

/* in the trench, listed first: a vent (a hot spring), rocks, a cave */
#define DEEP_LAYOUT_N  5
static const LayoutDef DEEP_LAYOUT[DEEP_LAYOUT_N] = {
    { LK_CAVE, 2, 0, TRENCH_MID_X - 10 },
    { LK_VENT, 1, 0, TRENCH_MID_X + 40 },
    { LK_ROCK, 2, 0, TRENCH_MID_X - 70 },
    { LK_ROCK, 1, 0, TRENCH_MID_X + 95 },
    { LK_ROCK, 0, 0, TRENCH_X0 + 70 }
};

/* ------------------------------------------------------------------ */
/*  Swaying plants: kelp, seagrass, sea fans and anemones. A plant is    */
/*  some fronds, each a chain of segments that lean with the water      */
/*  current at their own height. Detail 1: plain one pixel fronds, new  */
/*  pose every 4th tick. Detail 2: tapered fronds and leaves, every     */
/*  2nd tick. Detail 3: shading, lighter leaves, every tick.            */
/* ------------------------------------------------------------------ */
#define PLANT_KINDS     4           /* the first four layout kinds         */
#define PLANT_POSE_MAX 72           /* sideways offsets kept for one plant */
#define PLANT_BEND_MAX 70           /* most a segment may be pushed aside  */
#define PLANT_ROOT_SINK 2           /* roots go this far into the sand     */
static const uint8_t PLANT_RATE[4] = { 0, 4, 2, 1 };    /* by detail      */

#define LAYER_BACK           0  /* behind the fish                        */
#define LAYER_FRONT          1  /* in front of the fish and the bubbles   */

enum { LEAF_NONE, LEAF_BLADES, LEAF_KELP, LEAF_FAN, LEAF_TIPS };

typedef struct {
    uint8_t fronds;             /* fronds in a plant                      */
    uint8_t segs;               /* segments in a frond                    */
    uint8_t seg_len;            /* rise of a segment, pixels              */
    uint8_t width;              /* base width at detail 2 and 3           */
    int16_t gain;               /* sideways push per unit of current      */
    uint8_t spread;             /* fronds start up to this far apart      */
    uint8_t lean;               /* resting lean of a tip, up to this      */
    uint8_t leaf;               /* LEAF_...                               */
    uint8_t leaf_len;           /* longest leaf reach, pixels             */
    uint8_t box_hx;             /* redraw box: half width                 */
    uint16_t box_hy;            /*             and height                 */
} PlantKind;

static const PlantKind PLANT_KINDS_TAB[PLANT_KINDS] = {
    /* kelp: three tall stipes with blades and floats, swaying slowly */
    { 3, 24, 13, 3, 300, 10, 16, LEAF_KELP, 12, 100, 340 },
    /* seagrass: a clump of thin blades */
    { 6, 6, 10, 2, 700, 14, 10, LEAF_NONE, 0, 70, 70 },
    /* sea fan: a flat fan of branches that leans a little */
    { 7, 7, 8, 2, 120, 4, 34, LEAF_FAN, 3, 64, 64 },
    /* anemone: a crown of short waving tentacles on a column */
    { 11, 4, 5, 2, 900, 18, 16, LEAF_TIPS, 0, 44, 40 }
};

/* colours: by kind and variant, a colour, lit and shaded */
typedef struct { uint16_t col, hi, lo; } DecorPal;   /* a colour, lit, shaded */
static const DecorPal PLANT_PAL[PLANT_KINDS][LAYOUT_VARIANTS] = {
    { { PIX(130, 120,  40), PIX(190, 180,  70), PIX( 85,  75,  25) },    /* kelp */
      { PIX(120, 135,  45), PIX(180, 195,  80), PIX( 80,  90,  30) },
      { PIX(145, 115,  45), PIX(205, 170,  80), PIX( 95,  70,  25) },
      { PIX(110, 130,  55), PIX(170, 190,  90), PIX( 70,  85,  35) } },
    { { PIX( 80, 175,  70), PIX(160, 230, 110), PIX( 50, 125,  45) },    /* grass */
      { PIX( 95, 190,  80), PIX(175, 240, 120), PIX( 60, 135,  50) },
      { PIX( 70, 160,  85), PIX(150, 220, 130), PIX( 45, 115,  55) },
      { PIX(110, 185,  60), PIX(190, 235, 100), PIX( 70, 130,  40) } },
    { { PIX(160,  60, 170), PIX(215, 120, 225), PIX(110,  35, 120) },    /* fan */
      { PIX(220,  70,  70), PIX(250, 140, 120), PIX(150,  40,  45) },
      { PIX(240, 150,  40), PIX(255, 200, 100), PIX(170, 100,  25) },
      { PIX(200,  70, 140), PIX(240, 140, 190), PIX(140,  40,  95) } },
    { { PIX(240, 130, 180), PIX(255, 200, 225), PIX(190,  80, 140) },    /* anemone */
      { PIX(120, 220, 130), PIX(200, 255, 200), PIX( 70, 160,  90) },
      { PIX(250, 170,  90), PIX(255, 220, 160), PIX(200, 110,  50) },
      { PIX(170, 140, 240), PIX(220, 200, 255), PIX(120,  95, 190) } }
};
#define COL_KELP_FLOAT   PIX(200, 175,  70)
#define COL_ANEMONE_FOOT PIX(200, 110,  80)
#define ANEMONE_FOOT_H   7          /* the column under the crown          */
#define ANEMONE_FOOT_W   9

/* variation between fronds (and plants): picked by (frond + item * 3) & 7 */
static const int8_t  FROND_ROOT_DX[8] = { 0, -4, 3, -2, 5, -6, 2, -3 };
static const int8_t  FROND_LEAN[8]    = { 0, -5, 5, -8, 8, -3, 4, -6 };
static const uint8_t FROND_PCT[8]     = { 100, 80, 90, 70, 95, 85, 75, 88 };
/* the fronds of a fan and an anemone splay out: lean by frond number */
static const int8_t  SPLAY[11]        = { -8, 8, -5, 5, -2, 2, 0, -10, 10, -6, 6 };
#define PLANT_HEIGHT_N       8
static const uint8_t PLANT_HEIGHT_PCT[PLANT_HEIGHT_N] = {
    70, 100, 82, 112, 90, 62, 106, 78
};

/* ------------------------------------------------------------------ */
/*  Fixed decor: rocks, brain and branching coral, shipwrecks and vents. */
/*  Nothing here moves, so the only cost is redrawing where something    */
/*  passes in front. An item sits on the sand at the lowest point under  */
/*  it.                                                                  */
/* ------------------------------------------------------------------ */
#define DECOR_SINK           1  /* a decor item goes this far into the sand */

/* rocks: a few domes side by side (x offset, half width, height), by size */
static const uint8_t ROCK_DOME_COUNT[3] = { 1, 2, 3 };
static const int8_t  ROCK_DOME[3][3][3] = {
    { { 0, 14, 14 }, { 0, 0, 0 },    { 0, 0, 0 } },
    { { -4, 18, 20 }, { 14, 12, 12 }, { 0, 0, 0 } },
    { { -6, 26, 28 }, { 20, 16, 18 }, { -26, 12, 12 } }
};
#define ROCK_ROWS_MAX       30
static const uint8_t ROCK_BOX_HX[3] = { 16, 28, 40 };
static const uint8_t ROCK_BOX_H[3]  = { 17, 24, 32 };
static const DecorPal ROCK_PAL[2] = {
    { PIX(130, 125, 120), PIX(185, 180, 170), PIX( 80,  75,  75) },
    { PIX(140, 115,  95), PIX(195, 165, 135), PIX( 85,  68,  55) }
};
static const uint16_t ENCRUST_COLS[4] = {
    PIX(240, 120, 160), PIX(250, 200,  80), PIX(130, 210, 170), PIX(200, 120, 230)
};

/* caves: a rock arch (variants 0, 1) or an overhang open on one side
 * (2, 3), with a shadowed hollow under it where fish shelter at night */
static const uint8_t CAVE_HX[LAYOUT_VARIANTS]   = { 40, 54, 44, 58 };
static const uint8_t CAVE_H[LAYOUT_VARIANTS]    = { 34, 44, 36, 46 };
static const uint8_t CAVE_IN_HX[LAYOUT_VARIANTS] = { 24, 34, 28, 38 };
static const uint8_t CAVE_IN_H[LAYOUT_VARIANTS]  = { 21, 28, 23, 30 };
static const int8_t  CAVE_IN_X[LAYOUT_VARIANTS]  = { 0, 0, 22, 26 };  /* the hollow's middle */
#define CAVE_SHADOW_TOP     PIX( 18,  28,  40)
#define CAVE_SHADOW_BOT     PIX( 40,  55,  70)
#define CAVE_SHELTER_ODDS    2  /* about one fish in this many shelters     */
#define CAVE_SHELTER_SEE   420  /* and only in a cave this near            */

/* the sand: tracks that fade (sand.c) and puffs of stirred sand */
#define TRACKS_MAX          96
#define TRACK_LIFE        1500      /* ticks: fades in three steps          */
#define GRAINS_MAX          72
#define GRAIN_LIFE_MIN      40
#define GRAIN_LIFE_MAX      90
#define GRAIN_SINK           3      /* added to a grain's fall each tick    */
#define SAND_PUFF_COL       PIX(222, 208, 170)
#define CRAB_TRACK_PX        4      /* a crab leaves a print this often     */
#define BLENNY_SAND_ODDS     3      /* one hop in this many is to the sand  */
#define TURTLE_FLOOR_ODDS    4      /* one plan in this many: to the floor  */
#define TURTLE_FLOOR_UP     10      /* its middle this far above the sand   */
#define TURTLE_PUFF_TICKS   14      /* a puff this often as it brushes      */

/* the weather (weather.c) */
#define DROPS_MAX           64
#define DROPS_PER_TICK       4      /* new drops a tick in a full storm     */
#define DROP_SPEED           3      /* pixels a tick through the sky        */
#define DIMPLES_MAX         32
#define DIMPLE_LIFE         14      /* ticks                                */
#define COL_RAIN            PIX(200, 215, 235)
#define WX_RAIN_AMOUNT     150      /* how hard it rains (256: a storm)     */
#define WX_RAIN_DIM         40      /* clouds take this much light (of 256) */
#define WX_STORM_DIM        70      /* and a storm this much more           */
#define WX_WAVE_GAIN       360      /* a storm's waves are this much higher */
#define WX_CURRENT_GAIN    384      /* and its current this much stronger   */
#define LIGHTNING_ODDS     420      /* about one flash in this many ticks   */
#define LIGHTNING_TICKS      8
#define LIGHTNING_FLASH    150
#define STORM_PUFF_TICKS     8
#define WX_AUTO_CLEAR_PCT   55      /* AUTO: chances of each weather        */
#define WX_AUTO_RAIN_PCT    30
#define WX_AUTO_MIN_S       90      /* and how long it lasts, seconds       */
#define WX_AUTO_MAX_S      300
#define SKY_STORM           PIX(105, 115, 130)
#define MOON_PHASES          8      /* new, crescent, ..., full, ...        */
#define MOON_START           1      /* the first night's: a crescent        */
#define MOON_X            1500
#define MOON_Y               9
#define MOON_R               5
#define COL_MOON_DIM        PIX( 70,  75,  90)
#define SURF_CACHE_W       512      /* widest canvas the surface is kept for */

/* brain coral: a dome with winding grooves */
static const uint8_t BRAIN_RX[LAYOUT_VARIANTS] = { 20, 14, 26, 17 };
static const uint8_t BRAIN_H[LAYOUT_VARIANTS]  = { 18, 13, 22, 15 };
static const DecorPal BRAIN_PAL[LAYOUT_VARIANTS] = {
    { PIX(215, 190, 110), PIX(245, 225, 160), PIX(160, 135,  70) },
    { PIX(170, 200, 120), PIX(210, 235, 165), PIX(120, 150,  80) },
    { PIX(225, 160, 120), PIX(250, 200, 165), PIX(170, 110,  80) },
    { PIX(190, 170, 210), PIX(225, 210, 240), PIX(140, 120, 165) }
};

/* branching coral: a tree of short branches that fork, fixed by a seed */
#define BRANCH_DEPTH         4
#define BRANCH_LEN          14
#define BRANCH_BOX_HX       38
#define BRANCH_BOX_H        56
static const DecorPal BRANCH_PAL[LAYOUT_VARIANTS] = {
    { PIX(245, 150, 110), PIX(255, 200, 170), PIX(190, 100,  75) },
    { PIX(200, 120, 220), PIX(235, 180, 245), PIX(140,  80, 165) },
    { PIX(240, 220, 160), PIX(255, 245, 210), PIX(185, 165, 110) },
    { PIX(110, 180, 230), PIX(170, 220, 250), PIX( 70, 130, 180) }
};

/* a shipwreck: a hull lying on the sand and tilted a little, a broken mast,
 * portholes and a dark hole where a moray eel can live */
#define WRECK_HALF          95      /* half length of the hull               */
#define WRECK_H             58      /* height of the hull at the deck         */
#define WRECK_TILT          10      /* the bow is this much higher            */
#define WRECK_MAST_X        20
#define WRECK_MAST_H        70
#define WRECK_BOX_HX       (WRECK_HALF + 14)
#define WRECK_BOX_H        (WRECK_H + WRECK_TILT + WRECK_MAST_H + 6)
#define WRECK_HOLE_X       (-38)    /* the eel's hole, from the middle,       */
#define WRECK_HOLE_UP       16      /* this far up                            */
#define WRECK_HOLE_R         7
static const DecorPal WRECK_PAL = { PIX(120, 90, 60), PIX(165, 130, 90), PIX(75, 55, 35) };
#define WRECK_DARK          PIX( 20,  25,  35)
#define WRECK_RUST          PIX(160,  85,  45)
#define WRECK_MOSS          PIX( 90, 140,  70)

/* a vent: a short chimney of rock with a dark mouth */
#define VENT_HX             10
#define VENT_H              16
#define VENT_LIFT           (VENT_H + 1)
static const DecorPal VENT_PAL = { PIX(95, 90, 95), PIX(150, 140, 145), PIX(55, 50, 60) };

/* perches: the tops of rocks and brain coral, where blennies sit */
#define PERCH_MAX           (ROCKS_MAX + BRAIN_MAX)

/* ------------------------------------------------------------------ */
/*  Art style: the animals are drawn as shapes, as sprites (pictures     */
/*  baked from the shapes the first time they are needed, sprite.c), or  */
/*  as pixel art (hand-drawn pictures, art.c; an animal with no pixel    */
/*  art uses its sprites).                                              */
/* ------------------------------------------------------------------ */
#define SPRITE_KEY       0xF81F     /* the colour of nothing in a baked sprite */
#define SPRITE_SCRATCH_W    100     /* the largest picture that can be baked   */
#define SPRITE_SCRATCH_H     48
#define SPRITE_FISH_BYTES  49152    /* room for the pictures of each module;   */
#define SPRITE_DWELL_BYTES  8192    /* when one is full its animals are drawn  */
#define SPRITE_JELLY_BYTES 12288    /* as shapes instead                       */
#define SPRITE_CRIT_BYTES  16384
#define ART_FILE         "OCEANART.TXT"
#define ART_FILE_MAX       8192     /* bytes of user art kept                  */
#define ART_USER_MAX         16     /* pictures in it                          */
#define ART_PAL_MAX          16     /* colours in one picture                  */

/* ------------------------------------------------------------------ */
/*  Jellyfish: they drift in the open water, pulsing, very slowly. At    */
/*  night the pink ones glow.                                            */
/* ------------------------------------------------------------------ */
#define JELLY_Y_MIN          80     /* the water they hover in (bell base)    */
#define JELLY_Y_MAX         420
#define JELLY_SPEED_MIN       4     /* sideways, 1/256 pixel a tick           */
#define JELLY_SPEED_MAX      14
#define JELLY_PLAN_MIN      150     /* ticks a plan lasts                     */
#define JELLY_PLAN_MAX      450
#define JELLY_REST_PERCENT   25     /* chance a plan is to hold still         */
#define JELLY_VY_MAX          8     /* most it rises or sinks, 1/256 px a tick */
#define JELLY_DEPTH_RANGE   120
#define JELLY_FRAMES         10     /* pictures in one pulse                  */
#define JELLY_FRAME_TICKS     6
#define JELLY_PULSE_TICKS    (JELLY_FRAMES * JELLY_FRAME_TICKS)
static const int8_t JELLY_PULSE[JELLY_FRAMES][3] = {
    { 10,  9,  0 }, { 10,  9,  0 }, {  9, 10, -1 }, {  8, 11, -3 },
    {  7, 12, -5 }, {  7, 12, -5 }, {  8, 11, -4 }, {  9, 10, -2 },
    { 10,  9, -1 }, { 10,  9,  0 }
};
#define JELLY_WAVE_PH_FRAME  25
#define JELLY_WAVE_PH_ROW    22
#define JELLY_WAVE_PH_TENT   51
#define JELLY_BELL_RX_FULL   10
#define JELLY_SEED_MUL       2246822519u
#define JELLY_TENTACLES       5
static const int8_t JELLY_TENT_U[JELLY_TENTACLES]   = { -6, -3, 0, 3, 6 };
static const int8_t JELLY_TENT_LEN[JELLY_TENTACLES] = { 17, 20, 18, 20, 17 };
#define JELLY_WAVE_AMP        2
#define JELLY_BOX_HX         14
#define JELLY_BOX_UP         19
#define JELLY_BOX_DOWN       28
#define JELLY_LOOKS          3
typedef struct { uint16_t col, hi, lo, tent; uint8_t glows; } JellyLook;
static const JellyLook JELLY_LOOK[JELLY_LOOKS] = {
    { PIX(240, 140, 190), PIX(255, 205, 230), PIX(215, 100, 165), PIX(250, 170, 210), 1 },
    { PIX(185, 150, 240), PIX(225, 205, 255), PIX(150, 110, 215), PIX(205, 180, 250), 0 },
    { PIX(130, 230, 240), PIX(200, 250, 255), PIX( 80, 180, 210), PIX(160, 240, 250), 1 }
};
#define JELLY_GLOW_RIM      PIX( 90, 255, 220)

/* ------------------------------------------------------------------ */
/*  Battery indicator: top right of the screen.                          */
/* ------------------------------------------------------------------ */
#define BATT_X              242
#define BATT_Y                0
#define BATT_W               76
#define BATT_H               24
#define BATT_MARK_X          (BATT_X + 4)
#define BATT_ICON_X          (BATT_X + 14)
#define BATT_ICON_Y          (BATT_Y + 7)
#define BATT_BODY_W          20
#define BATT_BODY_H          10
#define BATT_KNOB_W           2
#define BATT_KNOB_Y           3
#define BATT_KNOB_H           4
#define BATT_FILL_W          16
#define BATT_FILL_H           6
#define BATT_TEXT_X          (BATT_X + 40)
#define BATT_TEXT_Y          (BATT_Y + 7)
#define BATT_FULL_PERCENT   100
#define BATT_LOW_PERCENT     20
#define BATT_EMPTY_PERCENT   10
#define BATT_FIRST_MS      1500u
#define BATT_READ_MS      10000u
#define BATT_MAX_FAILURES     3
#define BATT_TEXT_SIZE       16

/* ------------------------------------------------------------------ */
/*  Bottom dwellers: snails and shrimp, on the sand.                    */
/* ------------------------------------------------------------------ */
#define DWELLER_KINDS        2
#define DWELLER_SEED_MUL     2654435761u
enum { DW_SNAIL, DW_SHRIMP };
#define DWELLERS_MAX        (SNAILS_MAX + SHRIMP_MAX)
static const uint8_t DWELLER_SLOTS[DWELLER_KINDS] = { SNAILS_MAX, SHRIMP_MAX };
static const uint8_t DWELLER_FIRST[DWELLER_KINDS] = { 0, SNAILS_MAX };
static const uint8_t DWELLER_ROW[DWELLER_KINDS]   = { ROW_SNAILS, ROW_SHRIMP };

#define SNAIL_SPEED_MIN     25
#define SNAIL_SPEED_MAX     70
#define SNAIL_REST_PERCENT  30
#define SNAIL_PLAN_MIN      90
#define SNAIL_PLAN_MAX     300
#define SNAIL_TURN_ODDS      3

#define SHRIMP_WALK_MIN     60
#define SHRIMP_WALK_MAX    130
#define SHRIMP_PLAN_MIN     30
#define SHRIMP_PLAN_MAX    150
#define SHRIMP_WALK_PERCENT 45
#define SHRIMP_REST_PERCENT 20
#define SHRIMP_DART_SPEED 1100
#define SHRIMP_DART_MIN      5
#define SHRIMP_DART_MAX      8
#define SHRIMP_HOP_H         7
#define SHRIMP_AFTER_MIN    10
#define SHRIMP_AFTER_MAX    40
#define SHRIMP_FRAME_TICKS   5
#define SHRIMP_TURN_ODDS     3
#define CRAWL_SEEK_SPEED    90      /* a crawler heading for food          */

#define SNAIL_BOX_HX        12
#define SNAIL_BOX_H         14
#define SHRIMP_BOX_HX       24
#define SHRIMP_BOX_H        (SHRIMP_HOP_H + 22)

#define SNAIL_SHELL_U       (-3)
#define SNAIL_SHELL_RX       5
#define SNAIL_SHELL_H        8
#define SNAIL_FOOT_BACK      8
#define SNAIL_FOOT_FRONT     8
static const int8_t SNAIL_SPIRAL[][2] = {
    { 0, 3 }, { 1, 3 }, { 1, 4 }, { 0, 5 }, { -1, 5 }, { -2, 4 }, { -2, 3 },
    { -1, 2 }, { 0, 2 }, { 2, 2 }, { 3, 3 }, { 3, 4 }
};
#define SNAIL_SPIRAL_N      12
static const DecorPal SNAIL_SHELL_PAL = { PIX(200, 120, 80), PIX(245, 185, 140), PIX(140, 75, 50) };
#define SNAIL_BODY          PIX(220, 190, 140)
#define SNAIL_BODY_LO       PIX(175, 145, 100)
#define SNAIL_EYE           PIX( 20,  20,  30)

#define SHRIMP_PARTS         5
static const int8_t SHRIMP_PART[SHRIMP_PARTS][4] = {
    { -10, -8, 1, 4 },
    {  -8, -4, 2, 5 },
    {  -4,  0, 3, 7 },
    {   0,  4, 3, 8 },
    {   4,  9, 2, 7 }
};
#define SHRIMP_LEGS          3
static const int8_t SHRIMP_LEG_U[SHRIMP_LEGS] = { 5, 1, -3 };
#define SHRIMP_ANT_LEN      11
#define SHRIMP_COL          PIX(240, 110,  90)
#define SHRIMP_HI           PIX(255, 235, 225)
#define SHRIMP_LO           PIX(190,  70,  60)
#define SHRIMP_EYE          PIX( 20,  20,  30)

/* ------------------------------------------------------------------ */
/*  Critters: seahorses, moray eels, sea turtles, hermit crabs and       */
/*  blennies, each with ways of its own (critters.c).                    */
/* ------------------------------------------------------------------ */
#define CRITTER_SEED_MUL     2654435789u

/* seahorse: holds on to a kelp stipe or seagrass blade, then now and then
 * lets go and drifts, upright, to another */
#define HORSE_HOLD_MIN     600      /* ticks it holds on                  */
#define HORSE_HOLD_MAX    1800
#define HORSE_SPEED         40      /* 1/256 pixel a tick, each way       */
#define HORSE_BOX_HX         9
#define HORSE_BOX_UP        13
#define HORSE_BOX_DOWN      13
static const DecorPal HORSE_PAL[3] = {
    { PIX(255, 190,  60), PIX(255, 230, 140), PIX(205, 135,  30) },
    { PIX(240, 120, 150), PIX(255, 190, 210), PIX(185,  75, 105) },
    { PIX(150, 200, 120), PIX(205, 240, 170), PIX(100, 150,  80) }
};

/* moray eel: lives in a shipwreck's hole (or under a rock), pokes out, looks
 * round, goes back; now and then lunges; comes out for food nearby */
#define EEL_OUT_MAX         52      /* the most of it that comes out       */
#define EEL_LOOK_OUT        24      /* how far out it looks round          */
#define EEL_THICK            4      /* half thickness                      */
#define EEL_HIDE_MIN       150
#define EEL_HIDE_MAX       600
#define EEL_LOOK_MIN       150
#define EEL_LOOK_MAX       450
#define EEL_LUNGE_ODDS       4
#define EEL_BOX_HX          (EEL_OUT_MAX + 10)
#define EEL_BOX_HY          18
static const DecorPal EEL_PAL[2] = {
    { PIX(110, 140,  60), PIX(165, 190, 100), PIX( 70,  95,  35) },
    { PIX(150, 120,  60), PIX(210, 180, 110), PIX(100,  75,  35) }
};
#define COL_EEL_SPOT        PIX( 40,  50,  25)
#define COL_EEL_MOUTH       PIX(120,  30,  40)

/* sea turtle: swims slowly through the open water, now and then goes up to
 * breathe at the surface */
#define TURTLE_SPEED_MIN    70
#define TURTLE_SPEED_MAX   150
#define TURTLE_Y_MIN       120
#define TURTLE_Y_MAX       520
#define TURTLE_BREATHE_ODDS  5      /* one plan in this many goes up       */
#define TURTLE_FRAMES        4      /* flipper strokes                     */
#define TURTLE_FRAME_TICKS  10
#define TURTLE_BOX_HX       32
#define TURTLE_BOX_HY       18
static const DecorPal TURTLE_SHELL = { PIX(110, 130, 60), PIX(170, 185, 100), PIX(70, 85, 35) };
#define TURTLE_SKIN         PIX(170, 160, 110)
#define TURTLE_SKIN_LO      PIX(120, 110,  70)
#define TURTLE_PLATE        PIX( 80,  95,  45)

/* hermit crab: walks on the sand under a borrowed shell; a tap or a shark
 * sends it into the shell for a while */
#define CRAB_SPEED_MIN      40
#define CRAB_SPEED_MAX     100
#define CRAB_PLAN_MIN       60
#define CRAB_PLAN_MAX      240
#define CRAB_REST_PERCENT   35
#define CRAB_HIDE_TICKS    150
#define CRAB_FRAME_TICKS     4
#define CRAB_BOX_HX         13
#define CRAB_BOX_H          18
static const DecorPal CRAB_SHELL_PAL[3] = {
    { PIX(235, 215, 185), PIX(255, 245, 225), PIX(185, 160, 125) },
    { PIX(240, 170, 120), PIX(255, 215, 175), PIX(185, 120,  80) },
    { PIX(200, 190, 230), PIX(235, 225, 255), PIX(150, 140, 185) }
};
#define CRAB_BODY           PIX(225,  80,  50)
#define CRAB_BODY_LO        PIX(170,  50,  35)
#define CRAB_EYE            PIX( 15,  15,  20)

/* blenny: sits on rocks and coral, looks about, hops to another perch */
#define BLENNY_SIT_MIN      90
#define BLENNY_SIT_MAX     450
#define BLENNY_HOP_TICKS    40
#define BLENNY_HOP_H        26
#define BLENNY_HOP_RANGE   220      /* picks a perch within this           */
#define BLENNY_BOX_HX       10
#define BLENNY_BOX_UP        9
#define BLENNY_BOX_DOWN      3
static const DecorPal BLENNY_PAL[3] = {
    { PIX(240, 210,  80), PIX(255, 240, 160), PIX(185, 150,  40) },
    { PIX(150, 120, 200), PIX(205, 180, 240), PIX(100,  80, 150) },
    { PIX(210, 150, 100), PIX(245, 200, 150), PIX(150, 100,  60) }
};
#define COL_BLENNY_EYE      PIX( 20,  20,  25)

/* ------------------------------------------------------------------ */
/*  Edit mode: a marker on the sea floor that Left and Right move; Tab   */
/*  picks the kind, Enter puts one there, Backspace takes the nearest    */
/*  away, S saves the layout, R puts the starting layout back, E or Esc  */
/*  leaves.                                                              */
/* ------------------------------------------------------------------ */
#define EDIT_STEP            8      /* the marker moves this far a press   */
#define EDIT_PICK_R         40      /* the nearest item this close is taken */
#define EDIT_BOX_X           4
#define EDIT_BOX_Y          44
#define EDIT_BOX_W         312
#define EDIT_BOX_H          56
#define COL_EDIT_MARK      COL_YELLOW
#define COL_EDIT_PICK      COL_RED

/* the saved settings, on the SD card (a few bytes: a mark, a version, the
 * number of rows, then a count and a detail for each row, then a check) */
#define SETTINGS_FILE       "OCEAN.CFG"
#define SETTINGS_MARK0      'O'
#define SETTINGS_MARK1      'C'
#define SETTINGS_VERSION  3     /* raise it when rows are inserted     */
#define SETTINGS_FILE_MAX   160
#define SETTINGS_SAVE_TRIES   2

/* ------------------------------------------------------------------ */
/*  Settings panel (kept below the top 50 pixel rows of the screen)     */
/* ------------------------------------------------------------------ */
#define SPANEL_X        8
#define SPANEL_Y       58
#define SPANEL_W      304
#define SPANEL_TITLE_Y (SPANEL_Y + 6)
#define SPANEL_ROW_Y0  (SPANEL_Y + 26)
#define SPANEL_ROW_PITCH 12
#define PANEL_ROWS_MAX   12     /* rows shown at once; longer pages scroll */
#define PANEL_HELP_PITCH 13
#define SPANEL_HEAD      26
#define SPANEL_FOOT       8
#define SPANEL_H_MAX   (SPANEL_HEAD + PANEL_ROWS_MAX * SPANEL_ROW_PITCH + \
                        4 * PANEL_HELP_PITCH + SPANEL_FOOT)
#define SPANEL_LABEL_X (SPANEL_X + 12)
#define SPANEL_COUNT_X (SPANEL_X + 132)
#define SPANEL_DETAIL_X (SPANEL_X + 212)
#define SPANEL_ARROW_X (SPANEL_X + SPANEL_W - 22)

/* The pages of the panel. The key that opens a page, pressed again, closes
 * it and keeps the changes for the running program only; Enter keeps and
 * saves them to the SD card; Esc drops them. */
#define PANEL_PAGES      4
enum { PAGE_LIFE, PAGE_SOUND, PAGE_FLOOR, PAGE_WORLD };
typedef struct {
    uint8_t     first_row, rows;
    uint16_t    key;
    const char *title;
    uint8_t     help_count;
    const char *help[4];
} PanelPage;
static const PanelPage PANEL_PAGE_TAB[PANEL_PAGES] = {
    { ROW_SARDINE, ROW_SHRIMP - ROW_SARDINE + 1, PK_F1, "SEA LIFE", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: CHANGE", "TAB: COUNT / DETAIL",
        "F1: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } },
    { ROW_SND_PLOPS, ROW_SND_WHALE - ROW_SND_PLOPS + 1, PK_F2, "SOUNDS", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: OFF/ON", "SPACE: HEAR THE CHOSEN SOUND",
        "F2: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } },
    { ROW_KELP, ROW_BUBBLES - ROW_KELP + 1, PK_F3, "THE SEA FLOOR", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: CHANGE", "TAB: COUNT / DETAIL",
        "F3: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } },
    { ROW_CURRENT, ROW_BATTERY - ROW_CURRENT + 1, PK_F4, "THE WORLD", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: CHANGE", "TAB: COUNT / DETAIL",
        "F4: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } }
};
#define COL_FIELD_ON_BG  COL_YELLOW
#define COL_FIELD_ON_FG  COL_BLACK

#endif /* AQUARIUM_CONST_H */
