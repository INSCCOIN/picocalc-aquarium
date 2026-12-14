# PicoCalc Aquarium: plan

Author: Thomas Dzubin. Involvement: hands-on. Nothing below is built yet; this
is the proposal for review.

## Decided

- Side-view tank, three screens wide (960 x 320 world), view 320 x 320, panned
  with Left and Right only.
- Drawing is dirty-rectangle compose: only patches around things that moved are
  built off-screen and sent to the LCD.
- Settings panel opens on a key over the tank, changes apply live, settings are
  saved to the SD card.
- Per-type count and per-type detail level.
- Three art styles are built and chosen at run time from the settings panel, so
  they can be compared on the real screen: procedural shapes, pixel-art sprites,
  and a mix (sprite animals, procedural plants and bubbles).
- Starting cast: tetras, angelfish, goldfish, catfish, snails, shrimp, grass,
  fern, tall stem plant, moss, rocks, driftwood, castle, bubbler with bubbles.

## Proposed design (for your approval)

### Drawing

- The world is split into 32 x 32 tiles (10 x 10 visible). Every moving thing
  marks the tiles under its old and new bounding boxes dirty. A dirty tile is
  composed back to front into one 2 KB RGB565 buffer, then blitted. Dirty tiles
  that are side by side in a row are sent as one run to save LCD command
  overhead.
- Layers, back to front: water gradient with a slow light shimmer, back decor,
  back plants, rocks and driftwood, castle, animals, bubbles, front plants,
  water surface line.
- The background is never stored; it is computed per tile (the gradient is per
  row, sand and gravel from a cheap hash). This keeps RAM small enough for the
  RP2040.
- Panning marks every tile dirty once. Holding a key scrolls a few pixels a
  frame.
- All maths is integer (RP2040 has no FPU). Positions are fixed point.
- Frame rate is shown in the settings panel and optionally in a corner.

### Water current

- One global field `current(x, y, t)` made from two slow sines. Plants bend by
  the field at their height, bubbles drift sideways by it, loose things (a
  drifting leaf bit, fish waste) could follow later. A strong gust now and then
  adds life.
- A plant sways every frame, so its tiles are always dirty. Plant detail
  therefore also controls how often it re-poses (every frame, every 2nd, every
  4th), which is the main cost knob for plants.

### Settings and detail

- One row per type: count (0 up to a per-type maximum) and detail (1 to 3).
  Up/Down picks the row, Left/Right changes the count, a second key (Enter or
  Tab) switches the row between count and detail.
- Extra rows: art style, current strength, frame-rate readout on or off.
- Detail means different things per type: fish (silhouette, then fins and
  eye, then stripes and shading), plants (few segments, more segments, leaves
  and shading), bubbles (dot, ring, ring with highlight), and update rate as
  above.

### Files

- `aquarium.c`: main loop, world update, settings panel.
- `aquarium_const.h`: every constant and table (species, palettes, sprite
  bitmaps, panel rows).
- Likely extra pairs as it grows: `render.c/.h` (tile compose and primitives),
  `art_proc.c`, `art_sprite.c` (one per art style), `settings.c`. All plain C,
  all constants in headers.
- `platform.h` grows a small set of seams: blit a rectangle, read keys, read
  the microsecond clock, load and save a settings file.

## Stages

Status: all seven stages are built and flashed (V0.01A). Measured on the RP2040
with every count and detail at maximum: 12 frames a second idle with shapes, 15
with sprites (the default), about 8 while panning; with the defaults it is
considerably faster. Layout is a fixed table and plants sit in a back layer and a
front layer. Hand-drawn sprite art and a mixed style are not built (the sprites
are baked from the shapes); redraw tiles of 16 x 16 instead of 32 x 32 were
considered for speed and left out. Note: the first test PicoCalc could not show its
top 50 screen rows, so the panels sit below them; the battery indicator is the only
thing drawn at the top (its place is `BATT_X`, `BATT_Y` in `aquarium_const.h`; set `BATT_Y`
to 294 for the bottom right if the top rows cannot be seen).

1. Engine: platform seam, tile compose, water and sand background, panning,
   frame-rate readout, one bubbler as a first moving thing.
2. Settings panel with per-type count and detail, live, saved to SD.
3. Fish, procedural style: tetra school, angelfish, goldfish; swimming that
   goes off the view and back.
4. Plants and decor with the current.
5. Bottom dwellers: catfish, snails, shrimp.
6. Sprite style and mixed style, switchable in the panel. (Built as the Art
   style row: Shapes or Sprites for the animals, sprites baked from the shapes;
   hand-drawn art and a mixed style are left for later.)
7. Tuning on the hardware, README, CHANGELOG.

Each stage ends with a description of the change; nothing is built or flashed
until you say so.

## The ocean (0.02A)

Done:

- **World:** 1920 x 640 that wraps round sideways. A canvas is in world
  coordinates, and near the seam things are also drawn a world's width to the
  side.
- **Tiles:** 16 or 32 pixels, chosen at run time.
- **Second core:** while it is on, one run of tiles is sent to the LCD on
  core 1 while core 0 composes the next (two run buffers).
- **Light:** applied after the sea is composed, as a tint per band of rows from
  tables worked out when the light changes. Emissive things are drawn after it.
- **Sea floor:** a layout list of items (kind, variant, layer, x). The settings
  count says how many of each kind are shown, and edit mode changes the list.
- **New modules:**
  - `critters.c` holds the animals with ways of their own;
  - `life.c` holds life mode;
  - `art.c` holds the pixel art and the user's `OCEANART.TXT`;
  - `food.c`, `motes.c`, `light.c`, `layout.c` and `edit.c` hold the rest.

## Deeper water, weather and themes (0.03A)

- **The trench:** the world grew to three screens deep. `tank.c` keeps the
  sand's top for every column; right of the reef it falls in eased slopes to
  a floor 922 rows down, with rock in layers under the sand. The light tables
  go on darkening below the reef down to the dark zone. Layout items are
  squeezed out of the trench, which has its own rocks, a vent and a cave.
- **The deep fish** (lanternfish, anglerfish) keep to the trench floor's
  width and never rest. Their lights are drawn after the tint, like the
  jellyfish's glow.
- **Schools and sharks:** each tick, a school looks for the nearest shark to
  its leader. Each fish's place round the leader is pushed away from the
  shark's line (up or down by the side it is on, and forward if it is
  ahead), so the school parts and, once the shark has gone, closes again.
- **Caves:** a decor kind drawn as an arch or an overhang with a shadowed
  hollow. At night a fish may take a cave's hollow as its resting place.
- **Weather** (`weather.c`): rain and storm amounts ease towards what the
  weather wants. Drops are only made over the view; each leaves a dimple in
  the surface. The light takes a cloud factor and a lightning flash; the
  surface's height is worked out once per column per canvas.
- **Sand** (`sand.c`): rings of tracks (drawn by darkening the sand already
  there) and of grains of stirred-up sand.
- **Themes** (`theme.c`): the water rows, sand, rock and sky colours come
  from the chosen theme; `OCEANTHM.TXT` reads and writes them in the
  `OCEANART.TXT` style.

## Zoom (0.04A)

`render.c` keeps a zoom (`zin` / `zout` screen pixels per world pixel).
Dirty boxes in the world are scaled to the screen's tiles. For each dirty
run, the world under it is composed at world scale (in place at 100%, or in
a scratch buffer: small when zoomed in, then each pixel drawn as a block;
large when zoomed out, a strip at a time so the buffer stays small, then
2 x 2 blocks averaged), and then the screen's boxes and panels are drawn over
it at screen scale. The rest of the program asks `rd_view_w()` and
`rd_view_h()` how much of the world is in view.

## Seasons, visitors and power (0.05A)

- `seasons.c` works out the season from the days `light.c` counts (or the
  setting), hands `light.c` a tint for the water bands, scales the marine
  snow, and on spawning nights keeps a small pool of rising specks drawn
  after the tint. `decor.c` keeps a list of the corals for it.
- `visitors.c` has one big visitor near the surface (a manta, drawn
  normally, or a whale, drawn by darkening the water already drawn so it
  looks far off), one giant squid in the trench, the siphonophores, and the
  fixed deep things: smoke and tube worms at every vent below the dark zone,
  and the whale fall. It draws in three passes: behind everything, among the
  animals, and after the tint for what glows.
- Four new species are appended after the anglerfish, so the deep loop
  `SP_LANTERN..SP_ANGLER` stays as it was; each has a pixel-art picture.
- Power saver: the main loop still runs every tick, but only presents a
  frame every 66 ms; Auto reads the battery to decide.
- Calm motion: `weather.c` gives no lightning and smaller storm waves.

Ideas for later:

- Sound on the PC builds (and thunder).
- More pixel art for the older fish still drawn as shapes.
