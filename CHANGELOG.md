# Changelog

All notable changes to PicoCalc Ocean (formerly PicoCalc Aquarium).
Format loosely follows [Keep a Changelog](https://keepachangelog.com/);
the version here matches the `VERSION` define in `aquarium_const.h`.

## [Unreleased]

## [0.05A] - 2026-12-14

More sea life, seasons, coral spawning, and power and motion settings.

### Added
- Four new reef fish, each with its own pixel art (and a shape for the
  Shapes style):
  - royal gramma, purple in front and yellow behind, close to the rocks;
  - mandarinfish, orange with blue and green swirls, slow, just over the sand;
  - flame hawkfish, red, often perched still on the floor, then darting;
  - cleaner wrasse, white with a black stripe, which goes to visit the
    groupers and parrotfish by day.
- Visitors (a **Visitors** row on `F1`, and `V` to call one now):
  - manta rays glide through the open water, mostly in summer;
  - a whale's dark shape passes far off behind the reef, mostly in winter;
  - a giant squid comes to patrol the trench every few minutes;
  - siphonophores, chains of glowing beads, drift in the dark zone (a
    **Siphonophores** row on `F1`, 0 to 4);
  - the deep vents are black smokers, with red-plumed tube worms round
    their feet and dark smoke rising;
  - a whale's skeleton lies on the trench floor.
- Seasons (`S`, and a **Seasons** row on `F4`): off, auto (a season every 7
  days) or held at one. Each tints the water (green spring, clear summer,
  amber autumn, blue winter), changes how much plankton drifts, and brings
  its own visitors.
- Coral spawning (a **Coral spawning** row on `F4`: off, full moon, nightly):
  that night the corals near the view release glowing specks that rise to
  the surface.
- **Power** row on `F4`: Full, Saver (about 15 frames a second, sleeping in
  between) or Auto (Saver on battery, Full when charging). With Auto the
  battery is read even when the battery box is off.
- **Motion** row on `F4`: Full or Calm (no lightning flashes, gentler storm
  waves).

### Changed
- Up to 170 fish at once (was 151).
- The settings file holds more rows (version 3), and the life file is version
  3. Files saved by older versions are not read (the defaults are used);
  save again from this version.

## [0.04A] - 2026-12-14

### Added
- Zoom: `+` (or `=`, `Z`) zooms in and `-` (or `Shift`-`Z`) zooms out, about
  the middle of the view, through 50%, 100%, 200% and 400%. Zoomed out, four
  world pixels are averaged into one; zoomed in, each is drawn as a block.
  Panels, boxes and notices keep their size, and following, panning, feeding
  and snapshots work at any zoom. Edit mode goes back to 100%.

### Changed
- The renderer draws the world through its own callback (`rd_set_world`) and
  scales it onto the screen; what `rd_present` is given draws only the boxes
  and panels, in screen coordinates. `rd_screen_canvas` is gone.

## [0.03A] - 2026-12-14

Deeper water, weather, themes and new fish.

### Added
- The ocean is three screens deep (1920 x 960). Right of the reef a trench
  falls down rock walls to a dark zone, where only things that glow are
  bright.
- Six new fish:
  - lionfish, with a crown of striped spines and wide fans;
  - moorish idols, with a long trailing banner;
  - barracudas in the open water;
  - triggerfish, picasso-patterned or blue;
  - lanternfish, a school in the trench with rows of lights;
  - anglerfish near the trench floor, with a pulsing lure.
- Schools part round a passing shark, each fish moving out of its path, and
  close up again behind it, instead of every fish fleeing on its own.
- Weather (`W`, and the **Weather** row on `F4`): clear, rain, storm, or auto
  (the default, which changes by itself every few minutes).
  - Rain falls through the sky, dimples the surface and dims the light.
  - A storm brings bigger and quicker waves, a stronger current, lightning,
    and sand stirred up from the floor.
- The moon goes through its phases, one a night, from new to full and back.
- Themes (`T`, and the **Theme** row on `F4`): the colours of the water, sand,
  rock and sky. Ocean, Tropical, Kelp Forest, Arctic and Twilight are built
  in. `K` writes them all to `OCEANTHM.TXT`; up to three of your own are read
  from it with `L`. A theme may also set any setting by name (`KELP=14`).
- Sand that changes:
  - hermit crabs leave footprints and blennies a scuff where they land, and
    these fade over about a minute;
  - blennies sometimes hop down onto the sand;
  - sea turtles sometimes glide down and brush the floor in puffs of sand.
- Caves: rock arches and overhangs on the floor (a new **Caves** row on `F3`,
  and a **Cave** kind in edit mode). At night about half of the reef fish
  rest in the nearest cave's hollow.

### Changed
- Each existing kind of fish can have about 20% more at once (for example 38
  sardines, 20 chromis, 7 clownfish). With the new kinds there can be up to
  151 fish.
- Fish never swim into the sand or the rock.
- The rock and vent maximums are higher, to make room for the trench's own
  rocks and vent.
- Settings and layouts saved by 0.02A are not read (their format changed);
  the defaults are used instead.

## [0.02A] - 2026-12-14

The aquarium becomes an ocean.

### Added
- A world six screens wide and two deep (1920 x 640) that wraps round
  sideways; the arrow keys move the view both ways.
- A surface with waves and ripples, a sky, and light that fades with depth.
- A day and night cycle: dusk, night (stars, a moon, glowing jellyfish and
  motes) and dawn. The day lasts 5, 10, 30 or 60 minutes, or holds still.
  `N` jumps to the next time of day.
- Marine snow: motes that drift down, some glowing at night.
- Feeding (`F`): flakes land at the surface or over the view and sink. Fish
  chase them, and crabs, snails and shrimp eat what reaches the sand.
- Tapping the glass (`Space`) startles whatever is near.
- Following (`C` / `X`): the view follows a fish or a sea turtle.
- New fish:
  - sardines and chromis (schools);
  - clownfish that keep to their anemones;
  - blue and yellow tangs, angelfish, butterflyfish, parrotfish, groupers;
  - pufferfish that puff up when startled;
  - reef sharks that the other fish avoid.
- New animals:
  - seahorses that hold on to kelp and seagrass;
  - moray eels that live in the shipwreck;
  - sea turtles that go up to breathe;
  - hermit crabs;
  - blennies that hop from rock to rock.
- A new sea floor: kelp, seagrass, sea fans, anemones, brain and branch coral,
  rocks, a shipwreck and vents.
- Edit mode (`E`): add and take away items on the sea floor, and save the
  layout to `OCEAN.LAY`.
- Life mode (optional, off by default):
  - hunger, happiness, growing up, young ones, old age and snail eggs;
  - its state is kept in `OCEAN.LIF`.
- Hand-made pixel art (the new Pixel art style, now the default). It can be
  replaced with your own drawings in `OCEANART.TXT` on the SD card.
- 16 x 16 tiles as a setting beside 32 x 32.
- The RP2350 and RP2040 second core sends the tiles to the LCD while the first
  core composes the next run.
- The status box shows the tile size, the core and the time of day.
- New sounds: ocean surf, snapping shrimp, whale song and feeding plinks.
- A fourth settings page (`F4`, the world).
- `L` on the splash panel loads the settings, layout, pixel art and life state.
- GitHub Actions builds the RP2040 and RP2350 `.uf2` files and the Linux and
  Windows programs, and attaches them to a release for a `v` tag.

### Changed
- The tetras, rasboras, angelfish, goldfish and catfish have become ocean fish.
- The castle is now a shipwreck, the air stones are vents, and the plants are
  kelp, seagrass and coral.
- Files are now `OCEAN.CFG` and `OCEAnnnn.BMP`.
- Builds are named `ocean-RP2040.uf2`, `ocean-RP2350.uf2`, `ocean-Linux` and
  `ocean-Windows.exe`.

### Removed
- The filter trickle, drip and glug sounds.

## [0.01A] - 2026-12-09

First public release.

### Added
- A 2D side-view aquarium three screens wide (960 pixels); Left and Right pan
  the 320 x 320 view. Only the screen tiles under something that moved are
  redrawn.
- Fish: a school of tetras and a school of rasboras, angelfish, goldfish and
  corydoras catfish; fish come in several colour looks, some with stripes, turn
  at the tank ends, and now and then speed up for a few seconds.
- Jellyfish that hover in the upper water with a pulsing bell.
- Snails and shrimp on the sand; shrimp walk and dart in short hops.
- Plants (grass, fern, tall stem, moss) that sway with the water current and vary
  in height; decor (rocks, driftwood, a castle); air stones with rising bubbles.
- Sound: bubble plops, a filter trickle, a current swish, a surface drip and a
  big glug, each switched on or off on its own page; `Space` plays the chosen
  sound.
- Settings panel over the running tank, in three pages (`F1` animals and plants,
  `F2` sounds, `F3` the tank: rocks, driftwood, castle, air stones, bubbles,
  current, status box, battery and art style). Every kind of thing has a count and
  a detail level (1 to 3); changes show at once. The same key again keeps them for
  this run only, `Enter` saves them to `AQUARIUM.CFG` on the SD card, `Esc`
  abandons them. Press `L` on the splash to load the saved settings.
- A battery indicator at the top right (level, charging mark) that can be
  switched off, and an optional status box with frames a second, tiles sent and
  milliseconds a frame.
- An art style setting: Shapes, or Sprites (pictures of the animals made from the
  shapes the first time they are needed, a little faster).
- `F5` saves the screen as a numbered BMP on the SD card.
- Builds for the Raspberry Pi Pico and Pico 2 (PicoCalc firmware), Windows and
  Linux.
