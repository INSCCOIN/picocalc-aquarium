/*
 * aquarium_const.h - every constant of PicoCalc Aquarium: version, colours,
 * tank geometry, timing, screen positions and tables. The .c files hold only
 * code, so a new constant or a moved box goes here.
 *
 * Author: Thomas Dzubin
 */
#ifndef AQUARIUM_CONST_H
#define AQUARIUM_CONST_H

#include <stdint.h>

#include "platform.h"     /* the PK_ key codes the panel pages use */

/* Shown on the splash panel; the firmware build reads it from this line, so
 * keep it in the form  #define VERSION "V0.01A"  on one line. */
#define VERSION "V0.01A"

/* ------------------------------------------------------------------ */
/*  Pixel format: RGB565, as the LCD wants it                           */
/* ------------------------------------------------------------------ */
#define PIX(r, g, b) \
    ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* ------------------------------------------------------------------ */
/*  Geometry                                                            */
/* ------------------------------------------------------------------ */
#define VIEW_W        320       /* LCD size in pixels                    */
#define VIEW_H        320
#define WORLD_W       960       /* the tank is three screens wide        */
#define TILE_SIZE      32       /* dirty tile: 32 x 32 pixels            */
#define TILES_X       (VIEW_W / TILE_SIZE)
#define TILES_Y       (VIEW_H / TILE_SIZE)
#define RUN_BUF_PIXELS (VIEW_W * TILE_SIZE)   /* one row of tiles, 20 KB */

#define VIEW_START_X  ((WORLD_W - VIEW_W) / 2)  /* view starts mid tank  */
#define PAN_PX_PER_TICK 8       /* pan speed while a key is held         */

/* ------------------------------------------------------------------ */
/*  Timing                                                              */
/* ------------------------------------------------------------------ */
#define TICK_US          33333  /* one world update (about 30 a second)  */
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
#define COL_RED       PIX(255,  60,  60)   /* a small mark only (the battery fill) */
#define PANEL_FILL    PIX(  0,  25,  90)
#define PANEL_BORDER  PIX(235, 235, 235)

/* ------------------------------------------------------------------ */
/*  Water: gradient, surface, air above                                 */
/* ------------------------------------------------------------------ */
#define SURFACE_Y            6  /* the bright surface line               */
#define SURFACE_SHADE_ROWS   2  /* lighter rows just under the surface   */
#define AIR_COL        PIX(  0,   0,   0)
#define SURFACE_COL    PIX(225, 252, 255)
#define SURFACE_SHADE  PIX(120, 205, 240)
#define WATER_TOP_R   95        /* water colour just under the surface   */
#define WATER_TOP_G  195
#define WATER_TOP_B  235
#define WATER_BOT_R   35        /* water colour at the bottom            */
#define WATER_BOT_G   95
#define WATER_BOT_B  175

/* ------------------------------------------------------------------ */
/*  Sand: the top edge rolls gently, the surface is speckled            */
/* ------------------------------------------------------------------ */
#define SAND_BASE_Y   296       /* mean height of the sand surface       */
#define SAND_A1         4       /* long swell, pixels up or down         */
#define SAND_A2         2       /* short ripple, pixels up or down       */
#define SAND_MIN_Y    (SAND_BASE_Y - SAND_A1 - SAND_A2)  /* highest sand */
#define SAND_P1_NUM     3       /* swell phase per pixel = NUM / DEN     */
#define SAND_P1_DEN     4
#define SAND_P2_NUM     7       /* ripple phase per pixel = NUM / DEN    */
#define SAND_P2_DEN     2
#define SAND_COL_COUNT  8
static const uint16_t SAND_COLS[SAND_COL_COUNT] = {
    PIX(214, 184, 120), PIX(214, 184, 120), PIX(214, 184, 120),
    PIX(214, 184, 120), PIX(236, 210, 145), PIX(236, 210, 145),
    PIX(186, 154,  96), PIX(250, 232, 180)
};

/* ------------------------------------------------------------------ */
/*  Water current: two slow sines added; the result moves things        */
/*  sideways, in 1/256 pixel per tick. A phase runs 0..255 in a cycle.  */
/* ------------------------------------------------------------------ */
#define CUR_TIME_DIV1   6       /* slow tide: one phase step per 6 ticks */
#define CUR_X_DIV1      4       /* and one per 4 pixels along the tank   */
#define CUR_AMP1       48
#define CUR_TIME_DIV2   3       /* faster local eddy                     */
#define CUR_X_DIV2      2
#define CUR_Y_DIV2      4
#define CUR_AMP2       24
#define CURRENT_LEVELS  5       /* strength 0 (still water) to 4          */
static const int16_t CURRENT_SCALE[CURRENT_LEVELS] = { 0, 128, 256, 384, 512 };
/* plants lean harder than the water speed alone says at the higher levels:
 * percent of the push, by current level */
static const uint8_t PLANT_CURRENT_PCT[CURRENT_LEVELS] = { 100, 100, 100, 150, 220 };
                                /* 256 is the current as tuned above      */

/* ------------------------------------------------------------------ */
/*  Bubbler (air stone) and bubbles                                     */
/* ------------------------------------------------------------------ */
#define BUBBLES_MAX           96        /* size of the bubble pool       */
#define BUBBLE_LIFE_TICKS    270        /* about how long a bubble rises;
                                         * the bubble count sets how often
                                         * a new one starts: count / life */
#define STONES_MAX             3        /* air stones the tank can hold  */
static const int16_t STONE_X[STONES_MAX] = { 480, 170, 790 };  /* world x */
#define BUBBLER_JITTER         3        /* start x spread, pixels        */
#define STONE_RX               9
#define STONE_RY               5
#define STONE_LIFT             2        /* stone sits this far up        */
#define BUBBLE_VY_BASE       160        /* rise speed, 1/256 px per tick */
#define BUBBLE_VY_PER_R       60        /* extra rise speed per radius   */
#define BUBBLE_WOB_PH_STEP     6        /* wobble phase per tick         */
#define BUBBLE_WOB_SHIFT       2        /* wobble strength               */
#define BUBBLE_R_COUNT         8
static const uint8_t BUBBLE_R_TABLE[BUBBLE_R_COUNT] = { 1, 1, 1, 2, 2, 2, 3, 4 };
#define BUBBLE_R_MAX           4
#define COL_STONE      PIX(185, 195, 205)
#define COL_STONE_HI   PIX(235, 240, 245)
#define COL_STONE_LO   PIX(120, 135, 155)
#define COL_BUBBLE_FILL  PIX(160, 225, 250)
#define COL_BUBBLE_RING  PIX(215, 245, 255)
#define COL_BUBBLE_GLINT PIX(255, 255, 255)

/* ------------------------------------------------------------------ */
/*  Sound: everything is synthesized as it is needed, nothing recorded. */
/*  Plops (bubbles, drips, glugs) are a sine that rises a little and    */
/*  dies away quickly. Two quiet beds run all the time, a filter's      */
/*  trickle and a swish that follows the water current. The speakers    */
/*  are weak below about 800 Hz and shrill above about 2 kHz, so the    */
/*  notes sit between. Only some of the bubbles are heard, so the sound */
/*  stays relaxed. Sound is the same wherever the view is (not placed   */
/*  in the tank). Each kind of sound can be switched on or off on the   */
/*  F2 screen; the volume is the PicoCalc's own volume control.         */
/* ------------------------------------------------------------------ */
#define SOUND_RATE          32000   /* samples a second, one channel      */
#define SOUND_TARGET_FRAMES  3600   /* keep this much queued (about 112 ms) */
#define SOUND_CHUNK           256   /* samples made in one pass           */
#define SOUND_MIN_FILL        128   /* do not bother with less than this  */
#define SOUND_VOICES            6   /* plops that can ring at once        */
#define SOUND_PENDING_MAX       8   /* sounds waiting for their moment    */
#define SOUND_GAIN           7000   /* overall level, 1/32768             */
#define SOUND_KEEP_PERCENT     25   /* share of bubble events that sound  */
#define SOUND_SINE_BITS         8   /* the sine table has 256 entries     */
#define SOUND_JITTER_PERCENT    8   /* pitch spread between plops         */
#define SOUND_END_LEVEL        40   /* a voice below this level has ended */

#define SOUND_BLOOP             0   /* a bubble leaves the air stone      */
#define SOUND_PIP               1   /* a bubble pops at the surface       */
#define SOUND_DRIP              2   /* a drop falls from the hood         */
#define SOUND_GLUG              3   /* a trapped pocket of air lets go    */
#define SOUND_GLUG_B            4   /* the second half of a glug          */

/* bubbles, per bubble radius (1 to BUBBLE_R_MAX; entry 0 is not used) */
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

/* a plop: pitch, start level, fade time, pitch climb and the time it takes */
typedef struct {
    int16_t hz, amp, tau_ms, rise_percent, rise_ms;
} SineSound;

static const SineSound SOUND_DRIP_VOICE   = { 1650, 11000, 12, 25,  8 };
static const SineSound SOUND_GLUG_VOICE_A = {  850, 15000, 45, 50, 30 };
static const SineSound SOUND_GLUG_VOICE_B = {  720, 10000, 40, 50, 28 };

#define GLUG_GAP_MS           90    /* second half of a glug follows      */

/* Space on the sound page plays the chosen sound, on or off. A bubble plays
 * a bloop and then a pip; a bed (trickle or swish) is heard for a while, the
 * swish at a fixed current strength if the real one is weaker. */
#define PREVIEW_PIP_GAP_MS   260
#define PREVIEW_BUBBLE_R       2
#define BED_PREVIEW_MS      2500
#define SWISH_PREVIEW_STRENGTH 150

/* how long between one now and then sound and the next, in milliseconds */
#define DRIP_MIN_MS         5000
#define DRIP_MAX_MS        20000
#define GLUG_MIN_MS        20000
#define GLUG_MAX_MS        40000

/* the two beds: band filters, a level, and for the trickle
 * a slow swell made of two sines (phase units added to each a chunk, 65536 a
 * cycle) */
#define FILTER_A_HI         9300    /* 1700 Hz */
#define FILTER_A_LO         4764    /*  800 Hz */
#define FILTER_LEVEL        5000
#define FILTER_LFO1          169    /* about a 3 second swell             */
#define FILTER_LFO2           99    /* and a 5 second one                 */
#define FILTER_BASE          180    /* of 256: the steady part            */
#define FILTER_SWELL          38    /* of 256: each sine's share          */
#define SWISH_A_HI          7389    /* 1300 Hz */
#define SWISH_A_LO          3641    /*  600 Hz */
#define SWISH_LEVEL         8000
#define SWISH_SMOOTH_SHIFT     5    /* the swish follows the current slowly */
#define CURRENT_LEVEL_SCALE    3    /* the current (up to about 85, more at
                                     * the top strengths) times this, 255
                                     * at most, sets the swish level      */
#define SWISH_PROBE_Y        140    /* where in the water the current is read */

/* ------------------------------------------------------------------ */
/*  Status box (top left) and the notice box                            */
/* ------------------------------------------------------------------ */
/* The status box sits at the bottom: the top 50 pixel rows of the test
 * PicoCalc cannot be read. */
#define STATUS_X        2
#define STATUS_Y      294
#define STATUS_W      196
#define STATUS_H       24
#define STATUS_TEXT_X   6
#define STATUS_TEXT_Y1 296
#define STATUS_TEXT_Y2 306
#define STATUS_LEN     40       /* text buffer size                      */

#define NOTICE_X       40
#define NOTICE_Y      230
#define NOTICE_W      240
#define NOTICE_H       24
#define NOTICE_TEXT_Y 236
#define NOTICE_LEN     40       /* text buffer size                      */
#define NOTICE_MS    1500       /* how long a short notice stays         */
#define NOTICE_SAVED  "SETTINGS SAVED"
#define NOTICE_DISCARDED "CHANGES DISCARDED"
#define NOTICE_LIVE   "KEPT FOR NOW, NOT SAVED"
#define NOTICE_NOCARD "NO SD CARD: NOT SAVED"

/* ------------------------------------------------------------------ */
/*  Screen snapshot (F5): a 24-bit BMP of the screen in the SD card's   */
/*  root folder, AQUA0001.BMP, AQUA0002.BMP and so on                   */
/* ------------------------------------------------------------------ */
#define SNAP_NAME_FORMAT    "AQUA%04d.BMP"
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
#define SPLASH_X       16
#define SPLASH_Y       60
#define SPLASH_W      288
#define SPLASH_H      200
#define SPLASH_LINE_Y0 72
#define SPLASH_LINE_PITCH 16

typedef struct {
    const char *text;
    uint16_t    col;
} TextLine;

#define SPLASH_LINE_COUNT 11
static const TextLine SPLASH_LINES[SPLASH_LINE_COUNT] = {
    { "PICOCALC AQUARIUM",          COL_CYAN   },
    { VERSION,                      COL_CYAN   },
    { "BY THOMAS DZUBIN",           COL_WHITE  },
    { "",                           COL_WHITE  },
    { "LEFT / RIGHT: LOOK AROUND",  COL_WHITE  },
    { "F1: LIFE  F2: SOUNDS  F3: TANK", COL_WHITE  },
    { "F5: SNAPSHOT",               COL_WHITE  },
    { "ESC: BACK TO THE LOADER",    COL_WHITE  },
    { "",                           COL_WHITE  },
    { "L: LOAD SAVED SETTINGS",     COL_CYAN   },
    { "ANY OTHER KEY TO START",     COL_YELLOW }
};

/* ------------------------------------------------------------------ */
/*  Settings: one row for each kind of thing in the tank, with a count  */
/*  and a detail level. A row may have no count or no detail (its max   */
/*  is 0). A detail level runs from 1 up to detail_max. Add a row here  */
/*  (and its ROW_ number) when a new kind of thing is built.            */
/* ------------------------------------------------------------------ */
enum { ROW_TETRAS, ROW_RASBORAS, ROW_ANGELS, ROW_GOLDFISH, ROW_CATFISH,
       ROW_SNAILS, ROW_SHRIMP, ROW_JELLY, ROW_GRASS, ROW_FERN,
       ROW_STEM, ROW_MOSS, ROW_ROCKS, ROW_WOOD, ROW_CASTLE, ROW_STONES,
       ROW_BUBBLES, ROW_CURRENT, ROW_STATUS, ROW_BATTERY, ROW_ART,
       ROW_SND_PLOPS, ROW_SND_FILTER, ROW_SND_SWISH, ROW_SND_DRIP,
       ROW_SND_GLUG,
       ROW_COUNT };

#define TETRAS_MAX      24      /* most of each kind of fish             */
#define RASBORAS_MAX    16
#define ANGELS_MAX       6
#define GOLDFISH_MAX     6
#define CATFISH_MAX      6
#define JELLY_MAX        3
#define SNAILS_MAX       8      /* most of each kind of bottom dweller   */
#define SHRIMP_MAX       8
#define GRASS_MAX       12      /* most of each kind of plant            */
#define FERN_MAX         6
#define STEM_MAX         6
#define MOSS_MAX         8
#define ROCKS_MAX        8      /* most of each kind of decor            */
#define WOOD_MAX         3
#define CASTLE_MAX       2

typedef struct {
    const char *label;          /* at most 12 characters                 */
    uint8_t count_max, count_step, count_def;
    uint8_t detail_max, detail_def;
    uint8_t on_off;             /* 1: the count is shown as OFF or ON; 2: as
                                 * the name of a choice (ART_NAMES)      */
} SettingRow;

static const SettingRow SETTING_ROWS[ROW_COUNT] = {
    /* label         max step def  dmax ddef onoff */
    { "TETRAS",   TETRAS_MAX,   2,  8,   3,   3,   0 },
    { "RASBORAS", RASBORAS_MAX, 2,  6,   3,   3,   0 },
    { "ANGELFISH", ANGELS_MAX,  1,  2,   3,   3,   0 },
    { "GOLDFISH", GOLDFISH_MAX, 1,  2,   3,   3,   0 },
    { "CATFISH",  CATFISH_MAX,  1,  2,   3,   3,   0 },
    { "SNAILS",   SNAILS_MAX,   1,  3,   3,   3,   0 },
    { "SHRIMP",   SHRIMP_MAX,   1,  3,   3,   3,   0 },
    { "JELLYFISH", JELLY_MAX,   1,  2,   3,   3,   0 },
    { "GRASS",    GRASS_MAX,    1,  4,   3,   3,   0 },
    { "FERN",     FERN_MAX,     1,  2,   3,   3,   0 },
    { "TALL STEM", STEM_MAX,    1,  2,   3,   3,   0 },
    { "MOSS",     MOSS_MAX,     1,  2,   3,   3,   0 },
    { "ROCKS",    ROCKS_MAX,    1,  4,   3,   3,   0 },
    { "DRIFTWOOD", WOOD_MAX,    1,  1,   3,   3,   0 },
    { "CASTLE",   CASTLE_MAX,   1,  1,   3,   3,   0 },
    { "AIR STONES",    3,  1,  1,   2,   2,   0 },
    { "BUBBLES",      96,  8, 40,   3,   3,   0 },
    { "CURRENT",       4,  1,  4,   0,   0,   0 },
    { "STATUS BOX",    1,  1,  0,   0,   0,   1 },
    { "BATTERY",       1,  1,  1,   0,   0,   1 },
    { "ART STYLE",     1,  1,  1,   0,   0,   2 },
    /* the sounds (on the F2 screen): on or off */
    { "BUBBLE PLOPS",  1,  1,  1,   0,   0,   1 },
    { "FILTER TRICKLE", 1, 1,  1,   0,   0,   1 },
    { "CURRENT SWISH", 1,  1,  1,   0,   0,   1 },
    { "SURFACE DRIP",  1,  1,  1,   0,   0,   1 },
    { "BIG GLUG",      1,  1,  1,   0,   0,   1 }
};


/* ------------------------------------------------------------------ */
/*  Fish. Each kind has a row of the settings (count and detail), and   */
/*  a block of slots in the fish pool: the first n slots of a kind are  */
/*  the fish that are in the tank. Detail 1 is a plain body and tail,   */
/*  detail 2 adds fins, an eye and a wagging tail, detail 3 adds the    */
/*  markings and a lighter belly. All lengths are pixels; speeds are    */
/*  1/256 pixel per tick (a tick is TICK_US).                           */
/* ------------------------------------------------------------------ */
#define SPECIES_COUNT   5
enum { SP_TETRA, SP_RASBORA, SP_ANGEL, SP_GOLD, SP_CATFISH };
#define FISH_MAX        (TETRAS_MAX + RASBORAS_MAX + ANGELS_MAX + GOLDFISH_MAX + \
                         CATFISH_MAX)
static const uint8_t FISH_SLOTS[SPECIES_COUNT] = {
    TETRAS_MAX, RASBORAS_MAX, ANGELS_MAX, GOLDFISH_MAX, CATFISH_MAX
};
static const uint8_t FISH_FIRST[SPECIES_COUNT] = {
    0, TETRAS_MAX, TETRAS_MAX + RASBORAS_MAX,
    TETRAS_MAX + RASBORAS_MAX + ANGELS_MAX,
    TETRAS_MAX + RASBORAS_MAX + ANGELS_MAX + GOLDFISH_MAX
};
static const uint8_t FISH_ROW[SPECIES_COUNT] = {
    ROW_TETRAS, ROW_RASBORAS, ROW_ANGELS, ROW_GOLDFISH, ROW_CATFISH
};

#define STRIPE_NONE     0
#define STRIPE_TETRA    1       /* bright side stripe, red rear belly     */
#define STRIPE_ANGEL    2       /* two dark upright bands                 */
#define STRIPE_GOLD     3       /* a lighter back                         */
#define STRIPE_RASBORA  4       /* a dark stripe along the side           */
#define FISH_CORY_SPOTS 5       /* the catfish's dark spots: u, v of each    */
static const int8_t FISH_CORY_SPOT[FISH_CORY_SPOTS][2] = {
    { -6, -1 }, { -2, 0 }, { 2, -1 }, { -4, 2 }, { 0, 2 }
};
#define STRIPE_CORY     5       /* dark spots and a pair of barbels       */
#define STRIPE_CORY_LINES 6     /* two dark stripes along the side, barbels */

typedef struct {
    uint8_t rx, ry;             /* body half length and half height        */
    uint8_t tail_len, tail_half;/* tail length, half height at its tip     */
    uint8_t fin_top, fin_bottom;/* fin heights (0: none)                   */
    uint8_t fin_swept;          /* 1: the fins are tallest at the back     */
    uint8_t eye_back;           /* eye this far behind the nose            */
    uint8_t eye_up;             /* and this far above the centre line      */
    uint8_t eye_size;           /* 1 or 2 pixels                           */
    uint8_t school;             /* 1: swims in a school round a leader     */
    int16_t speed_min, speed_max;
    int16_t y_min, y_max;       /* depths the centre may have              */
} SpeciesDef;

static const SpeciesDef SPECIES[SPECIES_COUNT] = {
    /* tetra: small and quick */
    { 7, 3,  5, 3,  2, 2, 0,  2, 1, 1,  1,
      150, 380,  30, 200 },
    /* rasbora: small, a school of its own that swims lower than the tetras */
    { 6, 4,  5, 3,  2, 2, 0,  2, 1, 1,  1,
      130, 340,  50, 210 },
    /* angelfish: tall fins, slow and stately */
    { 6, 7,  6, 6,  9, 8, 1,  2, 2, 1,  0,
       60, 200,  40, 210 },
    /* goldfish: round, a big tail, lives lower in the tank */
    { 10, 7,  9, 8,  5, 4, 0,  3, 2, 2,  0,
       80, 260,  90, 232 },
    /* corydoras catfish: small, cruises low and stops now and then (a plan
     * with a speed under FISH_PAUSE_BELOW is a stop) */
    { 11, 5,  5, 3,  4, 1, 0,  3, 1, 1,  0,
        0, 150, 272, 285 }
};

/* What a fish looks like: colours and markings. A species has one look, or
 * three that the fish of that kind take in turn by slot (the first fish of a
 * kind has the first look, the second the second, and so on). A school is one
 * colour. mark and mark2 are used by the markings (STRIPE_...). */
typedef struct {
    uint8_t  stripe;            /* STRIPE_...                              */
    uint16_t body, belly, fin, mark, mark2;
} FishLook;

#define FISH_LOOKS_MAX   3
static const uint8_t FISH_LOOK_N[SPECIES_COUNT] = { 1, 1, 3, 3, 3 };
static const FishLook FISH_LOOK[SPECIES_COUNT][FISH_LOOKS_MAX] = {
    /* tetra: electric purple, a glowing green-cyan stripe, a yellow patch */
    { { STRIPE_TETRA,
        PIX(150,  60, 235), PIX(215, 160, 255), PIX(175,  90, 245),
        PIX( 60, 255, 190), PIX(255, 225,  50) } },
    /* rasbora: lemon yellow with a dark side stripe */
    { { STRIPE_RASBORA,
        PIX(255, 235,  40), PIX(255, 250, 160), PIX(255, 215,  30),
        PIX( 60,  25, 110), PIX( 60,  25, 110) } },
    /* angelfish: gold-yellow, violet, lime green, each with dark bars */
    { { STRIPE_ANGEL,
        PIX(255, 220,  50), PIX(255, 245, 150), PIX(255, 195,  40),
        PIX( 80,  45,  10), PIX( 80,  45,  10) },
      { STRIPE_ANGEL,
        PIX(170,  90, 235), PIX(225, 185, 255), PIX(140,  70, 215),
        PIX( 50,  20,  95), PIX( 50,  20,  95) },
      { STRIPE_ANGEL,
        PIX(120, 230,  40), PIX(205, 255, 135), PIX( 90, 205,  40),
        PIX( 20,  85,  30), PIX( 20,  85,  30) } },
    /* goldfish: orange with a lighter back, yellow with a dark back stripe,
     * purple-blue with a pale back */
    { { STRIPE_GOLD,
        PIX(255, 140,  25), PIX(255, 200, 100), PIX(255, 105,  15),
        PIX(255, 215, 130), PIX(255, 215, 130) },
      { STRIPE_GOLD,
        PIX(255, 235,  50), PIX(255, 250, 165), PIX(255, 210,  40),
        PIX(150,  85,  10), PIX(150,  85,  10) },
      { STRIPE_GOLD,
        PIX( 95,  95, 235), PIX(175, 175, 255), PIX(125, 105, 245),
        PIX(200, 235, 255), PIX(200, 235, 255) } },
    /* corydoras: tan with spots, green with two long stripes, yellow with
     * spots */
    { { STRIPE_CORY,
        PIX(200, 150,  85), PIX(240, 215, 165), PIX(170, 120,  65),
        PIX( 70,  45,  30), PIX(235, 205, 150) },
      { STRIPE_CORY_LINES,
        PIX( 70, 195,  95), PIX(175, 238, 155), PIX( 50, 155,  80),
        PIX( 15,  70,  40), PIX( 15,  70,  40) },
      { STRIPE_CORY,
        PIX(255, 220,  60), PIX(255, 245, 165), PIX(240, 190,  40),
        PIX(115,  70,  20), PIX(115,  70,  20) } }
};
#define FISH_PAUSE_BELOW   40   /* a plan slower than this is a stop      */
#define COL_FISH_EYE        PIX( 10,  10,  25)
#define COL_FISH_EYE_WHITE  PIX(250, 250, 250)

/* tail wag: four poses a cycle, the tip's sideways shift in pixels */
static const int8_t FISH_WAG[4] = { -2, 0, 2, 0 };
#define FISH_WAG_MAX        2
#define FISH_TAIL_BASE     14   /* tail phase (256 a cycle) added a tick  */
#define FISH_TAIL_SHIFT     5   /* plus speed >> this                     */
#define FISH_MARGIN         2   /* extra pixels in a fish's redraw box    */

/* swimming */
#define FISH_EDGE          40   /* turn round this close to a tank end    */
#define FISH_EDGE_SPEED_SHIFT 4 /* plus speed (1/256 pixel a tick) >> this, so a
                                 * fast fish turns early enough           */
#define FISH_EDGE_HARD     12   /* never closer than this                 */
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
#define FISH_DEPTH_RANGE   70   /* a new depth is within this of now      */

/* a school: each fish heads for a place round a leader nobody sees */
#define FISH_PULL          24   /* speed (1/256 pixel) per pixel away     */
#define FISH_PULL_MAX     300   /* most speed added to catch up           */
#define FISH_VMAX         800   /* a school's fastest swim (a burst)      */
#define FISH_FLIP_MIN      40   /* faces the way it swims above this      */
#define FISH_SWIM_X         6   /* a place drifts this far sideways       */
#define FISH_SWIM_Y         5   /* and up and down                        */
static const int8_t TETRA_OFF[TETRAS_MAX][2] = {
    {   0,   0 }, { -12,  -6 }, { -12,   7 }, {  12,  -7 },
    {  12,   6 }, { -26,   1 }, {  26,  -2 }, {   0, -15 },
    {   1,  14 }, { -20, -15 }, { -21,  14 }, {  21, -14 },
    {  20,  13 }, { -34,  -7 }, {  34,   6 }, {  -6, -22 },
    {   7,  21 }, { -30, -20 }, { -31,  19 }, {  31, -21 },
    {  30,  19 }, { -16,   0 }, {  16,   2 }, {  -3,   4 }
};
static const int8_t RASBORA_OFF[RASBORAS_MAX][2] = {
    {   0,   0 }, { -10,  -5 }, { -10,   6 }, {  10,  -6 },
    {  10,   5 }, { -22,   1 }, {  22,  -1 }, {   0, -12 },
    {   1,  11 }, { -18, -12 }, { -19,  11 }, {  19, -11 },
    {  18,  10 }, { -28,  -5 }, {  28,   5 }, {  -5,   3 }
};

/* ------------------------------------------------------------------ */
/*  Plants. Each kind has a row of the settings and a block of slots,   */
/*  every slot a fixed place in the tank (the first n slots of a kind   */
/*  are the plants that are in it, so the first plants are spread far   */
/*  apart). A plant is some fronds, each a chain of segments that lean  */
/*  with the water current at their own height; moss does not sway.     */
/*  Detail 1: plain one pixel fronds, new pose every 4th tick. Detail   */
/*  2: tapered fronds and leaves, every 2nd tick. Detail 3: shading,    */
/*  lighter leaves, every tick.                                         */
/* ------------------------------------------------------------------ */
#define PLANT_KINDS     4
enum { PL_GRASS, PL_FERN, PL_STEM, PL_MOSS };
#define PLANTS_MAX      (GRASS_MAX + FERN_MAX + STEM_MAX + MOSS_MAX)
static const uint8_t PLANT_SLOTS[PLANT_KINDS] = { GRASS_MAX, FERN_MAX, STEM_MAX, MOSS_MAX };
static const uint8_t PLANT_FIRST[PLANT_KINDS] = {
    0, GRASS_MAX, GRASS_MAX + FERN_MAX, GRASS_MAX + FERN_MAX + STEM_MAX
};
static const uint8_t PLANT_ROW[PLANT_KINDS] = { ROW_GRASS, ROW_FERN, ROW_STEM, ROW_MOSS };

#define PLANT_POSE_MAX      48  /* sideways offsets kept for one plant    */
#define PLANT_BEND_MAX      60  /* most a segment may be pushed aside     */
#define PLANT_ROOT_SINK      2  /* roots go this far into the sand        */
static const uint8_t PLANT_RATE[4] = { 0, 4, 2, 1 };    /* by detail      */

#define LAYER_BACK           0  /* behind the fish                        */
#define LAYER_FRONT          1  /* in front of the fish and the bubbles   */

typedef struct {
    uint8_t fronds;             /* 0: a mound that does not move          */
    uint8_t segs;               /* segments in a frond                    */
    uint8_t seg_len;            /* rise of a segment, pixels              */
    uint8_t width;              /* base width at detail 2 and 3           */
    int16_t gain;               /* sideways push per unit of current      */
    uint8_t spread;             /* fronds start up to this far apart      */
    uint8_t lean;               /* resting lean of a tip, up to this      */
    uint8_t leaf;               /* 0 none, 1 leaflets, 2 leaves           */
    uint8_t leaf_len;           /* longest leaflet or leaf reach, pixels  */
    uint8_t box_hx, box_hy;     /* redraw box: half width, height         */
    uint16_t col, hi, lo;
} PlantKind;

static const PlantKind PLANT_KINDS_TAB[PLANT_KINDS] = {
    /* grass: a clump of short blades */
    { 5, 7, 16, 4, 700, 12, 12, 0, 0, 64, 114,
      PIX( 95, 205,  60), PIX(185, 240, 100), PIX( 60, 150,  40) },
    /* fern: arching fronds with leaflets */
    { 5, 9, 16, 4, 600, 8, 28, 1, 8, 92, 148,
      PIX( 80, 190,  80), PIX(170, 240, 120), PIX( 50, 135,  55) },
    /* tall stem: one long stalk with leaves, reaching high */
    { 1, 14, 9, 2, 450, 0,  6, 2, 4, 48, 128,
      PIX(120, 205,  55), PIX(200, 245, 100), PIX( 75, 150,  40) },
    /* moss: low rounded mounds */
    { 0, 0,  0, 0,   0, 0,  0, 0, 0, 34, 20,
      PIX(125, 175,  50), PIX(185, 225,  85), PIX( 85, 125,  40) }
};

/* variation between fronds (and plants): picked by (frond + slot * 3) & 7 */
static const int8_t  FROND_ROOT_DX[8] = { 0, -4, 3, -2, 5, -6, 2, -3 };
static const int8_t  FROND_LEAN[8]    = { 0, -5, 5, -8, 8, -3, 4, -6 };
static const uint8_t FROND_PCT[8]     = { 100, 80, 90, 70, 95, 85, 75, 88 };

/* how tall a whole plant is, in percent of its kind's height; plant number i
 * of a kind takes entry (i * 5 + kind * 3) & 15, so neighbours differ and
 * every size turns up. The tallest times the tallest frond must stay inside
 * the kind's box_hy (the box is scaled by the same percent). */
#define PLANT_HEIGHT_N       16
static const uint8_t PLANT_HEIGHT_PCT[PLANT_HEIGHT_N] = {
    62, 100, 78, 118, 90, 55, 108, 72, 120, 85, 96, 66, 112, 80, 104, 70
};

/* moss mounds: x offset, half width, height */
#define MOSS_DOMES           3
static const int8_t MOSS_DOME[MOSS_DOMES][3] = { { -16, 16, 10 }, { 0, 22, 14 }, { 16, 16, 10 } };

/* ------------------------------------------------------------------ */
/*  Art style: the animals are drawn as shapes, or as sprites, pictures */
/*  baked from the shapes the first time they are needed (sprite.c).    */
/* ------------------------------------------------------------------ */
#define ART_SHAPES            0
#define ART_SPRITES           1
static const char *const ART_NAMES[2] = { "SHAPES", "SPRITES" };
#define SPRITE_KEY       0xF81F     /* the colour of nothing in a baked sprite */
#define SPRITE_SCRATCH_W     56     /* the largest picture that can be baked   */
#define SPRITE_SCRATCH_H     48
#define SPRITE_FISH_BYTES  32768    /* room for the pictures of each module;   */
#define SPRITE_DWELL_BYTES  8192    /* when one is full its animals are drawn  */
#define SPRITE_JELLY_BYTES 12288    /* as shapes instead                       */

/* ------------------------------------------------------------------ */
/*  Jellyfish: they hover in the upper water, pulsing, and drift sideways */
/*  very slowly. A pulse is JELLY_FRAMES pictures, each held a few ticks. */
/* ------------------------------------------------------------------ */
#define JELLY_Y_MIN          70     /* the water they hover in (bell base)    */
#define JELLY_Y_MAX         150
#define JELLY_EDGE           30     /* turn round this close to a tank end    */
#define JELLY_SPEED_MIN       4     /* sideways, 1/256 pixel a tick           */
#define JELLY_SPEED_MAX      12     /* (about a pixel a second)               */
#define JELLY_PLAN_MIN      150     /* ticks a plan lasts                     */
#define JELLY_PLAN_MAX      450
#define JELLY_REST_PERCENT   25     /* chance a plan is to hold still         */
#define JELLY_VY_MAX          5     /* most it rises or sinks, 1/256 px a tick */
#define JELLY_FRAMES         10     /* pictures in one pulse                  */
#define JELLY_FRAME_TICKS     6
#define JELLY_PULSE_TICKS    (JELLY_FRAMES * JELLY_FRAME_TICKS)
/* by picture: bell half width, bell height, lift (negative is up) */
static const int8_t JELLY_PULSE[JELLY_FRAMES][3] = {
    { 10,  9,  0 }, { 10,  9,  0 }, {  9, 10, -1 }, {  8, 11, -3 },
    {  7, 12, -5 }, {  7, 12, -5 }, {  8, 11, -4 }, {  9, 10, -2 },
    { 10,  9, -1 }, { 10,  9,  0 }
};
#define JELLY_WAVE_PH_FRAME  25     /* tentacle wave phase (256 a cycle): by    */
#define JELLY_WAVE_PH_ROW    22     /* picture, by row down the tentacle and    */
#define JELLY_WAVE_PH_TENT   51     /* by tentacle                              */
#define JELLY_BELL_RX_FULL   10     /* the tentacle places are for this width   */
#define JELLY_SEED_MUL       2246822519u
#define JELLY_TENTACLES       5
static const int8_t JELLY_TENT_U[JELLY_TENTACLES]   = { -6, -3, 0, 3, 6 };
static const int8_t JELLY_TENT_LEN[JELLY_TENTACLES] = { 13, 15, 14, 15, 13 };
#define JELLY_WAVE_AMP        2     /* sideways swing of a tentacle, pixels   */
#define JELLY_BOX_HX         14     /* redraw box: half width                 */
#define JELLY_BOX_UP         19     /* above the bell base                    */
#define JELLY_BOX_DOWN       24     /* below it (tentacles, lift)             */
#define JELLY_LOOKS          3      /* colours by slot: pink, lavender, mauve */
typedef struct { uint16_t col, hi, lo, tent; } JellyLook;
static const JellyLook JELLY_LOOK[JELLY_LOOKS] = {
    { PIX(240, 140, 190), PIX(255, 205, 230), PIX(215, 100, 165), PIX(250, 170, 210) },
    { PIX(185, 150, 240), PIX(225, 205, 255), PIX(150, 110, 215), PIX(205, 180, 250) },
    { PIX(225, 140, 215), PIX(250, 200, 245), PIX(180, 100, 180), PIX(235, 170, 230) }
};

/* ------------------------------------------------------------------ */
/*  Battery indicator: top right of the screen. A battery               */
/*  filled to the charge level, a plus while charging, the percentage.  */
/* ------------------------------------------------------------------ */
#define BATT_X              242     /* the box it sits in                     */
#define BATT_Y                0
#define BATT_W               76
#define BATT_H               24
#define BATT_MARK_X          (BATT_X + 4)
#define BATT_ICON_X          (BATT_X + 14)
#define BATT_ICON_Y          (BATT_Y + 7)
#define BATT_BODY_W          20
#define BATT_BODY_H          10
#define BATT_KNOB_W           2
#define BATT_KNOB_Y           3     /* from the top of the body               */
#define BATT_KNOB_H           4
#define BATT_FILL_W          16     /* width when full, inside the outline    */
#define BATT_FILL_H           6
#define BATT_TEXT_X          (BATT_X + 40)
#define BATT_TEXT_Y          (BATT_Y + 7)
#define BATT_FULL_PERCENT   100
#define BATT_LOW_PERCENT     20     /* this or less: yellow */
#define BATT_EMPTY_PERCENT   10     /* this or less: red fill */
#define BATT_FIRST_MS      1500u    /* first read, after the start            */
#define BATT_READ_MS      10000u    /* then this often                        */
/* After this many reads in a row with no level, stop asking: a controller
 * that cannot answer can be left with a jammed keyboard link. */
#define BATT_MAX_FAILURES     3
#define BATT_TEXT_SIZE       16

/* ------------------------------------------------------------------ */
/*  Bottom dwellers: snails and shrimp, on the sand. They stand in front  */
/*  of the decor and behind the fish, each on the sand at its own x, so   */
/*  they follow the ripples. Speeds are 1/256 pixel a tick.               */
/* ------------------------------------------------------------------ */
typedef struct { uint16_t col, hi, lo; } DecorPal;   /* a colour, lit, shaded */

#define DWELLER_KINDS        2
#define DWELLER_SEED_MUL     2654435761u
enum { DW_SNAIL, DW_SHRIMP };
#define DWELLERS_MAX        (SNAILS_MAX + SHRIMP_MAX)
static const uint8_t DWELLER_SLOTS[DWELLER_KINDS] = { SNAILS_MAX, SHRIMP_MAX };
static const uint8_t DWELLER_FIRST[DWELLER_KINDS] = { 0, SNAILS_MAX };
static const uint8_t DWELLER_ROW[DWELLER_KINDS]   = { ROW_SNAILS, ROW_SHRIMP };
#define DWELLER_EDGE        14      /* turn round this close to a tank end   */

#define SNAIL_SPEED_MIN     25
#define SNAIL_SPEED_MAX     70
#define SNAIL_REST_PERCENT  30      /* chance a plan is to stay put          */
#define SNAIL_PLAN_MIN      90      /* ticks a plan lasts                    */
#define SNAIL_PLAN_MAX     300
#define SNAIL_TURN_ODDS      3      /* one plan in this turns the snail      */

#define SHRIMP_WALK_MIN     60
#define SHRIMP_WALK_MAX    130
#define SHRIMP_PLAN_MIN     30
#define SHRIMP_PLAN_MAX    150
#define SHRIMP_WALK_PERCENT 45      /* of the plans; some rest, the rest dart */
#define SHRIMP_REST_PERCENT 20
#define SHRIMP_DART_SPEED 1100
#define SHRIMP_DART_MIN      5      /* ticks of a dart (a hop of 20 to 35 px) */
#define SHRIMP_DART_MAX      8
#define SHRIMP_HOP_H         7      /* highest point of a dart, pixels        */
#define SHRIMP_AFTER_MIN    10      /* ticks to settle after a dart           */
#define SHRIMP_AFTER_MAX    40
#define SHRIMP_FRAME_TICKS   5      /* legs change this often when walking    */
#define SHRIMP_TURN_ODDS     3

/* the redraw box of each: half width, height above the foot */
#define SNAIL_BOX_HX        12
#define SNAIL_BOX_H         14
#define SHRIMP_BOX_HX       24
#define SHRIMP_BOX_H        (SHRIMP_HOP_H + 22)

/* snail: shell (centre offset, half width, height), foot length each way,
 * colours */
#define SNAIL_SHELL_U       (-3)
#define SNAIL_SHELL_RX       5
#define SNAIL_SHELL_H        8
#define SNAIL_FOOT_BACK      8
#define SNAIL_FOOT_FRONT     8
static const int8_t SNAIL_SPIRAL[][2] = {   /* du from the shell centre, row  */
    { 0, 3 }, { 1, 3 }, { 1, 4 }, { 0, 5 }, { -1, 5 }, { -2, 4 }, { -2, 3 },
    { -1, 2 }, { 0, 2 }, { 2, 2 }, { 3, 3 }, { 3, 4 }
};
#define SNAIL_SPIRAL_N      12
static const DecorPal SNAIL_SHELL_PAL = { PIX(140, 85, 45), PIX(205, 140, 85), PIX( 90, 55, 30) };
#define SNAIL_BODY          PIX(200, 165, 110)
#define SNAIL_BODY_LO       PIX(160, 125,  80)
#define SNAIL_EYE           PIX( 20,  20,  30)

/* shrimp: body parts from the tail to the head (u0, u1, v0, v1 from the
 * foot, the head toward +u), the tail fan, three pairs of legs (u), the
 * antennae (u of the root) and colours */
#define SHRIMP_PARTS         5
static const int8_t SHRIMP_PART[SHRIMP_PARTS][4] = {
    { -10, -8, 1, 4 },      /* the tail fan  */
    {  -8, -4, 2, 5 },      /* third segment */
    {  -4,  0, 3, 7 },      /* second        */
    {   0,  4, 3, 8 },      /* first         */
    {   4,  9, 2, 7 }       /* head          */
};
#define SHRIMP_LEGS          3
static const int8_t SHRIMP_LEG_U[SHRIMP_LEGS] = { 5, 1, -3 };
#define SHRIMP_ANT_LEN      11
#define SHRIMP_COL          PIX(235, 140, 120)
#define SHRIMP_HI           PIX(255, 210, 190)
#define SHRIMP_LO           PIX(190,  95,  85)
#define SHRIMP_EYE          PIX( 20,  20,  30)

/* ------------------------------------------------------------------ */
/*  Decor: boulders, driftwood and castles, fixed in the tank. They stand */
/*  behind the fish. Nothing here moves, so the only cost is redrawing    */
/*  where a fish or a plant passes in front. A decor item sits on the     */
/*  sand, at the lowest point of the sand under it.                       */
/* ------------------------------------------------------------------ */
#define DECOR_KINDS          3
enum { DC_ROCK, DC_WOOD, DC_CASTLE };
#define DECOR_MAX           (ROCKS_MAX + WOOD_MAX + CASTLE_MAX)
static const uint8_t DECOR_SLOTS[DECOR_KINDS] = { ROCKS_MAX, WOOD_MAX, CASTLE_MAX };
static const uint8_t DECOR_FIRST[DECOR_KINDS] = { 0, ROCKS_MAX, ROCKS_MAX + WOOD_MAX };
static const uint8_t DECOR_ROW[DECOR_KINDS]   = { ROW_ROCKS, ROW_WOOD, ROW_CASTLE };
#define DECOR_SINK           1  /* a decor item goes this far into the sand */

/* the places (x in the tank) and a variant for every slot: a rock's size
 * (0 small, 1 medium, 2 large), which way a piece of driftwood lies (0 or 1);
 * the order is rocks, driftwood, castles. Air stones stand at 170, 480, 790. */
static const int16_t DECOR_X[DECOR_MAX] = {
    640, 215, 405, 45, 560, 105, 745, 335,      /* rocks     */
    575, 95, 700,                               /* driftwood */
    275, 875                                    /* castles   */
};
static const uint8_t DECOR_VARIANT[DECOR_MAX] = {
    2, 1, 0, 2, 0, 0, 0, 1,
    0, 1, 1,
    0, 0
};

/* rocks: a few domes side by side (x offset, half width, height), by size */
static const uint8_t ROCK_DOME_COUNT[3] = { 1, 2, 3 };
static const int8_t  ROCK_DOME[3][3][3] = {
    { { 0, 14, 14 }, { 0, 0, 0 },    { 0, 0, 0 } },
    { { -4, 18, 20 }, { 14, 12, 12 }, { 0, 0, 0 } },
    { { -6, 26, 28 }, { 20, 16, 18 }, { -26, 12, 12 } }
};
#define ROCK_ROWS_MAX       30  /* the tallest dome (28) and one more      */
static const uint8_t ROCK_BOX_HX[3] = { 16, 28, 40 };   /* redraw box, by size */
static const uint8_t ROCK_BOX_H[3]  = { 17, 24, 32 };
static const DecorPal ROCK_PAL[2] = {
    { PIX(135, 135, 140), PIX(190, 190, 195), PIX( 80,  80,  90) },     /* grey  */
    { PIX(140, 120, 100), PIX(195, 170, 140), PIX( 85,  70,  55) }      /* brown */
};

/* driftwood: a branch lying on the sand, thick at the root end, arching
 * a little off the sand in the middle, with one short stub; the half length,
 * the thickness at the two ends, the arch, the stub (its distance from the
 * middle, its length) and the redraw box */
#define WOOD_HALF           60
#define WOOD_T_ROOT         15
#define WOOD_T_TIP           7
#define WOOD_ARCH            6
#define WOOD_STUB_AT        24
#define WOOD_STUB_LEN       24
#define WOOD_BOX_HX         (WOOD_HALF + 8)
#define WOOD_BOX_H          (WOOD_T_ROOT + WOOD_ARCH + WOOD_STUB_LEN + 4)
static const DecorPal WOOD_PAL = { PIX(125, 85, 45), PIX(175, 130, 80), PIX( 75, 48, 26) };

/* a castle: two towers and a keep between them, an arched gate; the sizes
 * (the castle is 111 wide), measured from the middle of the foot */
#define CASTLE_TOWER_X0     29      /* a tower runs from this to ...         */
#define CASTLE_TOWER_X1     55      /* ... this, each side of the middle     */
#define CASTLE_TOWER_H     104
#define CASTLE_KEEP_X       28      /* the keep runs from -28 to 28          */
#define CASTLE_KEEP_H       70
#define CASTLE_MERLON_W      5
#define CASTLE_MERLON_H      7
#define CASTLE_GATE_HW      10      /* half width of the gate                */
#define CASTLE_GATE_H       24      /* straight part, the arch is on top     */
#define CASTLE_BRICK_H       8
#define CASTLE_BOX_HX       58
#define CASTLE_BOX_H       128
static const DecorPal CASTLE_PAL = { PIX(150, 150, 165), PIX(200, 200, 215), PIX( 95,  95, 115) };
#define CASTLE_DARK         PIX( 25,  25,  45)
#define CASTLE_MORTAR       PIX(115, 115, 135)

/* the places: x in the tank, and the layer, for every slot of every kind in
 * the order grass, fern, tall stem, moss. Air stones stand at 170, 480, 790. */
static const int16_t PLANT_X[PLANTS_MAX] = {
    300, 830, 560, 70, 660, 235, 915, 405, 125, 735, 600, 20,   /* grass     */
    620, 90, 350, 860, 240, 700,                                /* fern      */
    440, 930, 210, 690, 40, 330,                                /* tall stem */
    520, 120, 745, 380, 860, 270, 640, 20                       /* moss      */
};
static const uint8_t PLANT_LAYER[PLANTS_MAX] = {
    0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0,
    0, 0, 1, 0, 1, 0,
    0, 1, 0, 1, 0, 1,
    0, 0, 0, 0, 0, 0, 0, 0
};

/* the saved file, on the SD card (a few bytes: a mark, a version, the
 * number of rows, then a count and a detail for each row, then a check) */
#define SETTINGS_FILE       "AQUARIUM.CFG"
#define SETTINGS_MARK0      'A'
#define SETTINGS_MARK1      'Q'
#define SETTINGS_VERSION     10     /* raise it when rows are inserted     */
#define SETTINGS_FILE_MAX    80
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
#define PANEL_ROWS_MAX   12     /* the longest page                       */
#define PANEL_HELP_PITCH 13     /* between help lines                     */
#define SPANEL_HEAD      26     /* from the top to the first row          */
#define SPANEL_FOOT       8     /* below the last help line               */
/* the tallest page, which is what has to be redrawn when one closes */
#define SPANEL_H_MAX   (SPANEL_HEAD + PANEL_ROWS_MAX * SPANEL_ROW_PITCH + \
                        4 * PANEL_HELP_PITCH + SPANEL_FOOT)
#define SPANEL_LABEL_X (SPANEL_X + 12)
#define SPANEL_COUNT_X (SPANEL_X + 140)
#define SPANEL_DETAIL_X (SPANEL_X + 204)
#define SPANEL_ARROW_X (SPANEL_X + SPANEL_W - 22)   /* more rows above or below */

/* The pages of the panel: F1 is the display settings and F2 the sounds. The
 * key that opens a page, pressed again, closes it and keeps the changes for
 * the running program only; Enter keeps and saves them to the SD card; Esc
 * drops them. */
#define PANEL_PAGES      3
enum { PAGE_DISPLAY, PAGE_SOUND, PAGE_TANK };
typedef struct {
    uint8_t     first_row, rows;
    uint16_t    key;                /* opens the page, and keeps live changes */
    const char *title;
    uint8_t     help_count;
    const char *help[4];
} PanelPage;
static const PanelPage PANEL_PAGE_TAB[PANEL_PAGES] = {
    { ROW_TETRAS, ROW_MOSS - ROW_TETRAS + 1, PK_F1, "ANIMALS AND PLANTS", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: CHANGE", "TAB: COUNT / DETAIL",
        "F1: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } },
    { ROW_SND_PLOPS, ROW_SND_GLUG - ROW_SND_PLOPS + 1, PK_F2, "SOUNDS", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: OFF/ON", "SPACE: HEAR THE CHOSEN SOUND",
        "F2: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } },
    { ROW_ROCKS, ROW_ART - ROW_ROCKS + 1, PK_F3, "THE TANK", 4,
      { "UP/DOWN: ROW  LEFT/RIGHT: CHANGE", "TAB: COUNT / DETAIL",
        "F3: KEEP LIVE, DO NOT SAVE", "ENTER: SAVE   ESC: CANCEL" } }
};
#define COL_FIELD_ON_BG  COL_YELLOW /* the field being changed            */
#define COL_FIELD_ON_FG  COL_BLACK

#endif /* AQUARIUM_CONST_H */
