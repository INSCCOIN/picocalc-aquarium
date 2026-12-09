# PicoCalc Aquarium

Author: Thomas Dzubin    License: MIT    Version: see `VERSION` in
[`aquarium_const.h`](aquarium_const.h)

A program for the ClockworkPi **PicoCalc** (Raspberry Pi Pico or Pico 2), also
buildable for Windows and Linux. A 2D side-view aquarium that is three screens
wide: the screen shows one third and Left and Right pan the view. The tank has
water, a surface, a rolling sand floor, a gentle water current, fish (two
schools and three single kinds), jellyfish, snails and shrimp, plants, rocks,
driftwood, a castle, air stones sending up bubbles, and the sounds of a tank. See
[`PLAN.md`](PLAN.md) for how it was built.

Only the tiles of the screen under something that moved are redrawn, so the
cost grows with how much moves. The status box (switched on with a row on the tank page) shows frames a second,
tiles sent per frame and the milliseconds a frame took.

## Screenshots

The tank at three places along its width (the view pans with Left and Right):

![The left of the tank](screenshots/left.png)
![The middle of the tank](screenshots/middle.png)
![The right of the tank](screenshots/right.png)

The splash panel, and the three settings pages (`F1` animals and plants, `F2`
sounds, `F3` the tank):

![The splash panel](screenshots/splash.png)
![The F1 page: animals and plants](screenshots/f1.png)
![The F2 page: sounds](screenshots/f2.png)
![The F3 page: the tank](screenshots/f3.png)

## Settings

`F1` opens the settings panel over the running tank. Every kind of thing has
a row with a **count** and a **detail** level, so you can choose more of
something drawn simply or fewer drawn richly, and watch what it costs in the
status box. The list scrolls when it has more rows than fit (a small arrow at the
right shows that more lie above or below). Changes show at once, and the panel has three pages: `F1` is the
animals and plants (the first table below), `F3` the tank itself (rocks, driftwood,
castle, air stones, bubbles, current and the status box, the second table) and `F2`
the sounds (see Sound below); any of the three keys swaps to that page while the
panel is up. Every row starts at its highest detail level (3, or 2 where the
most is 2). There are three ways to leave the panel:

- the key that opened the page, pressed again (`F1`, `F2` or `F3`), **keeps the changes for this run only** and does not
  touch the SD card, so they are gone at the next start;
- `Enter` keeps them and **saves** them to `AQUARIUM.CFG` in the root folder of
  the SD card; it is **not** read automatically: press `L` on the splash panel
  to load it (see Controls), otherwise the program starts with the defaults;
- `Esc` **abandons** them and puts every value back as it was when the panel
  opened (changes you kept live earlier stay).

| Row | Count | Detail |
|---|---|---|
| Tetras | 0 to 24 (steps of 2) | 1 plain, 2 fins, eye and a wagging tail, 3 glowing stripe and yellow patch |
| Rasboras | 0 to 16 (steps of 2) | 1 plain, 2 fins, eye and a wagging tail, 3 dark side stripe and lighter belly |
| Angelfish | 0 to 6 | 1 plain, 2 fins, eye and a wagging tail, 3 dark bars |
| Goldfish | 0 to 6 | 1 plain, 2 fins, eye and a wagging tail, 3 back stripe and lighter belly |
| Catfish | 0 to 6 | 1 plain, 2 fins, eye and a wagging tail, 3 spots or stripes, pale belly and barbels |
| Snails | 0 to 8 | 1 foot and shell, 2 shaded shell and eye stalks, 3 spiral on the shell and eyes |
| Shrimp | 0 to 8 | 1 plain body, 2 legs that walk, eye and long antennae, 3 darker back, lighter belly and claws |
| Jellyfish | 0 to 3 | 1 plain bell, 2 waving tentacles, 3 glowing rim, lighter top and darker inner patch |
| Grass | 0 to 12 clumps | 1 plain blades, redrawn every 4th tick; 2 tapered, every 2nd; 3 shaded, every tick |
| Fern | 0 to 6 | as grass, with leaflets (lighter at 3) |
| Tall stem | 0 to 6 | as grass, with leaves (lighter at 3) |
| Moss | 0 to 8 mounds | 1 plain, 2 lighter dots, 3 shaded |

The tank page (`F3`):

| Row | Count | Detail |
|---|---|---|
| Rocks | 0 to 8 | 1 plain domes, 2 lit top and shaded foot, 3 lit and shaded sides and speckles |
| Driftwood | 0 to 3 | 1 plain, 2 lit top and shaded underside, 3 wood grain and a knot |
| Castle | 0 to 2 | 1 plain stone, 2 shaded edges and windows, 3 brick lines and a portcullis |
| Air stones | 0 to 3 | 1 plain, 2 with highlight and shading |
| Bubbles | 0 to 96 in the water at a time | 1 dot, 2 ring, 3 ring with a glint |
| Current | 0 (still) to 4 (strong, the default) | none |
| Status box | off or on (starts off) | none |
| Battery | off or on | none |
| Art style | Shapes or Sprites (starts on Sprites) | none |

The sound page has a row for each kind of sound (see Sound), each on or off.

## Plants

Grass, ferns and tall stems stand in the sand at fixed places across the whole
tank, so the same plants are always in the same spots and a higher count adds
plants without moving the others (the first ones are spread far apart). Each
frond is a chain of segments, and each segment leans with the water current at
its own height, so a plant sways and ripples as the current changes and moves
more in a stronger current (strength 0 makes them stand still). Some plants stand
in front of the fish and bubbles, the rest behind them, so the fish swim
between them. Moss is a low mound that does not move. The detail level of a
plant also sets how often its pose is worked out, which is the main cost of
plants on the screen.

## Jellyfish

One to three jellyfish (two by default) hover in the upper water, pink and lavender.
Each bell pulses about every two seconds, lifting a little and sinking back, while
the jellyfish drifts sideways very slowly (about a pixel a second), now and then
holding still and slowly changing depth. They pass in front of and behind the
fish.

## Art style

The `Art style` row on the tank page (`F3`) chooses how the animals (fish,
jellyfish, snails and shrimp) are drawn. **Shapes** builds each animal from
rectangles every time it is drawn. **Sprites** makes a small picture of each animal
the first time it is needed (a kind, a colour look, a tail or leg pose) and then
copies that picture, mirrored and thinned for a turn in the same way. At present
the sprites are baked from the shapes, so the two styles look the same (they differ
by a few pixels while a fish is turning); the sprite machinery is there so that
hand-made pictures can be dropped in later. Changing a detail level makes the
pictures of that kind of animal again. Sprites use some memory (up to about 50 KB
across all animals); if a store of pictures were ever full, the animals that do not
fit are drawn as shapes. Plants, rocks, castle and bubbles are always shapes.

## Battery indicator

The top right of the screen shows a small battery
filled to the charge level and the percentage. The fill is green, yellow at 20% or
less and red at 10% or less; while the charger is connected it is cyan with a `+`.
The level is read from the keyboard controller about every 10 seconds (the first
reading comes a moment after the start, and shows `--%` until then). If the
controller gives no answer three times in a row the program stops asking, and the
indicator stays at `--%`. It can be switched off with the `Battery` row on the
tank page (`F3`); then nothing is read. On a computer there is no reading, so it
shows `--%`.

## Bottom dwellers

Three kinds of animal live on the sand. The **corydoras catfish** are fish (they
turn like the others): small and tan with dark spots, they swim low over the sand
at their own pace and now and then stop. The **snails** creep along the sand,
rest, and sometimes turn round. The **shrimp** are pinkish and nearly see-through:
they walk on little legs, rest, and now and then dart in a short hop that lifts
them off the sand. Snails and shrimp keep their feet on the sand's ripples, pass
in front of the rocks, driftwood and castle, and stay on the sand (they do not
climb). All of them go all the way along the three-screen tank.

## Decor

Rocks, driftwood and castles stand on the sand at fixed places, behind the fish
(the fish swim in front of them) and behind the plants that are in the front
layer. A higher count adds items without moving the others. The rocks are
rounded boulders in three sizes (small, medium and large piles of domes) in grey
or brown; the driftwood is a gnarled branch about 120 pixels long that lies on
the sand following its ripples, arches a little off it in the middle and has a
short stub; the castle is grey stone, about 110 wide and 120 tall, with two
towers, battlements, a keep and an arched gate. None of it moves, so decor costs
nothing but the redrawing where a fish or a plant passes in front of it.

## Fish

The tank is three screens wide and the fish swim in all of it, so most are out
of sight at any time and swim in and out of the view as you pan. The fish are
bright: the tetras are electric purple and the rasboras lemon yellow, each school
all one colour, while angelfish, goldfish and catfish come in three looks that the
fish of a kind take in turn (angelfish gold-yellow, violet and lime green;
goldfish orange, yellow and purple-blue; catfish tan, green with two long stripes,
and yellow). With two angelfish you see the first two looks, with three all of
them, and so on. Tetras swim as
a loose school round a leader nobody sees, and the small gold rasboras are a
second school with a leader of their own (a different swimming depth), so the
two schools drift about separately; angelfish and goldfish each go their
own way, slowly changing speed and depth every few seconds. Now and then a fish, or a school's leader (so the whole school), bursts to a much higher speed for a few seconds. At a tank end, or
now and then for no reason, a fish turns: it thins to a line and comes out facing
the other way. The fish are drawn from a few shapes, not from pictures, so the
detail level only changes how much is drawn (see the table above). The
current does not push the fish.

## Sound

Everything is synthesized as it is needed (nothing is recorded) and sent to the
two speakers through the PWM pins with DMA, so drawing the screen or saving to
the SD card does not interrupt it. Notes sit between about 800 and 2000 Hz, so
none is shrill. The sound is the same wherever the view is. Each kind can be
switched on or off on the sound page (`F2`), where `Space` plays the chosen sound
at once (on or off), so the rare ones can be judged; there is no volume setting, use the
PicoCalc's own volume control. At most six sounds ring at once. On the PC builds
there is no sound yet.

| Row | What you hear |
|---|---|
| Bubble plops | a soft rising "bloop" as a bubble leaves an air stone and a tiny "pip" as it pops at the surface; smaller bubbles are a little higher; only about one bubble in four is heard |
| Filter trickle | a soft, steady water hiss with a slow swell, like a filter's outflow |
| Current swish | a gentle whoosh that rises and falls with the water current (so it is silent when the current is 0 and louder when it is strong) |
| Surface drip | a small "plink" of a drop from the hood, every 5 to 20 seconds |
| Big glug | a deeper two-part bubble burp, every 20 to 40 seconds |

## Files

```
aquarium.c                 main loop, keys, status box and panels
aquarium_const.h           every constant: version, colours, geometry, timing, tables
render.c, render.h         the dirty-tile screen and the drawing calls
tank.c, tank.h             the tank: water, sand, current, air stones and bubbles
settings.c, settings.h     the counts and detail levels, and their file on the SD card
panel.c, panel.h           the settings panel
fish.c, fish.h             the fish: swimming, schooling and drawing
jellies.c, jellies.h       the jellyfish
sprite.c, sprite.h         baked pictures of the animals (the Sprites art style)
battery.c, battery.h       the battery indicator
plants.c, plants.h         the plants: swaying fronds and moss
decor.c, decor.h           the decor: rocks, driftwood, castles
dwellers.c, dwellers.h     the snails and shrimp (the catfish are in fish.c)
fixmath.h                  small integer helpers (sine, clamp)
sound.c, sound.h           the sounds of the tank (plops, beds, drips and so on), synthesized
snapshot.c, snapshot.h     the F5 screen snapshot (BMP file)
platform.h                  the whole interface to the machine: display, keys, font, clock, BOOTSEL, exit to the loader
platform_pico.c             clock, sleep, SD card files, sound stream (PWM and DMA), BOOTSEL and loader exit on the Pico SDK (PicoCalc firmware)
platform_starter.c          display, keyboard and font through the starter drivers (also used by the desktop build)
platform_pico_const.h       constants for platform_pico.c: the UF2 Loader hand-off values
CMakeLists.txt              builds the firmware, reusing picocalc-text-starter-main/drivers/*
desktop/                    Desktop (SDL2) build, Windows and Linux: CMakeLists.txt, shim_desktop.cmake
                            (shared build logic), the small shim that stands in for the PicoCalc
                            drivers, and platform_desktop.c
pico_sdk_import.cmake       standard Pico SDK locator
picocalc-text-starter-main/ vendored driver layer (see License; do not edit)
LICENSE, CHANGELOG.md       MIT licence; version history
```

## Controls

| Key | Where | Does |
|---|---|---|
| any key except `ESC` and `L` | splash panel | shows the tank with the default settings |
| `ESC` | splash panel | asks "LEAVE THE PROGRAM?"; `Y` leaves for the PicoCalc UF2 Loader menu (it asks the loader for its menu through the watchdog scratch registers; with no loader installed the program just restarts, and on a PC it closes), any other key goes back to the program |
| `Left` / `Right` | tank | pans the view while the key is held |
| `F1` | tank (or the splash panel) | opens the display settings page |
| `F2` | tank (or the splash panel) | opens the sound settings page |
| `F3` | tank (or the splash panel) | opens the tank settings page (rocks, driftwood, castle, air stones, bubbles, current, status box) |
| `L` | splash panel | loads the settings saved on the SD card, then shows the tank (any other key starts with the defaults) |
| `Up` / `Down` | settings panel | picks the row |
| `Left` / `Right` | settings panel | changes the chosen count or detail (or switches a sound off or on) |
| `Tab` | settings panel | switches between the count and the detail of the row |
| `Space` | sound page | plays the chosen sound now, whether it is on or off (a bubble plays a bloop then a pip; the trickle and the swish are heard for about 2.5 seconds, the swish as for a medium current) |
| `F1`, `F2`, `F3` | settings panel | the key of the page shown closes the panel and keeps the changes for this run only (no SD card write); the other key swaps pages |
| `Enter` | settings panel | saves the settings to the SD card and closes the panel |
| `ESC` | settings panel | closes the panel and drops the changes made since it opened |
| `ESC` | tank | back to the splash panel |
| `~` (SHIFT + backtick) | everywhere | reboots into BOOTSEL (USB drive) mode at once, with no question |
| `F5` | everywhere | saves the screen exactly as it is (panels and status box included) as the next free `AQUA0001.BMP`, `AQUA0002.BMP` and so on in the root folder of the SD card (a 24-bit, 320 x 320 BMP; on a PC, the current folder). A box says the name, or that it failed (no card). The tank stands still for the second or so the file takes to write |

## Building

### With the Raspberry Pi Pico VS Code extension (easiest)

Open this folder, pick the board (Pico or Pico 2) and press Compile.

### From a terminal

Set `PICO_SDK_PATH` to your Pico SDK checkout (SDK 2.2.0), then:

```bash
cmake -B build-rp2350 -G Ninja -DPICO_BOARD=pico2
ninja -C build-rp2350
```

For a Pico or Pico W use `-DPICO_BOARD=pico` or `-DPICO_BOARD=pico_w`. The
result is **`aquarium-RP2350.uf2`** (or `-RP2040.uf2`), also copied to this
folder.

### On Windows

A small SDL2 layer in [`desktop/`](desktop/) stands in for the PicoCalc's LCD,
keyboard and audio drivers. From an MSYS2 UCRT64 shell with SDL2 installed:

```bash
cmake -S desktop -B build-windows -G Ninja
ninja -C build-windows
```

The result is **`aquarium-Windows.exe`** in this folder (SDL2 is linked
statically, so it is a single file). The PC keyboard takes the place of the
PicoCalc's, and `~` closes the program.

### Linux

With the SDL2 development package installed (for example `libsdl2-dev`):

```bash
cmake -S desktop -B build-linux
cmake --build build-linux
```

The result is **`aquarium-Linux`** plus **`libSDL2-2.0.so.0`** in this folder.
Keep the two files together; the executable finds the library beside itself.

## Flashing

Hold BOOTSEL while powering the PicoCalc on, or press `~` in the program. A
drive named `RPI-RP2` appears; copy the `.uf2` file onto it.

## License

This project's own code and docs (`aquarium.c`, the build files, this
`README.md`) are released under the MIT License, see [`LICENSE`](LICENSE).
Copyright © 2026 Thomas Dzubin.

### Third-party

`picocalc-text-starter-main/` is a vendored copy of
[**picocalc-text-starter**](https://github.com/BlairLeduc/picocalc-text-starter)
by Blair Leduc (the LCD, audio and south-bridge keyboard drivers). It is **not**
relicensed by this project: it keeps its own MIT license at
[`picocalc-text-starter-main/LICENSE`](picocalc-text-starter-main/LICENSE),
Copyright © 2025 Blair Leduc. The Raspberry Pi Pico SDK it builds against is
licensed separately by Raspberry Pi Ltd. (BSD-3-Clause).

The vendored copy is Blair Leduc's `picocalc-text-starter` v0.17 (commit `0bfdb5d`),
with **one small local fix** that is not in his repository yet: in
`picocalc-text-starter-main/drivers/sdcard.c`, a command is not sent to a card that
is still busy after the 0.5 s wait.

The SD card file system is ChaN's FatFs, built from the copy that comes with the
Pico SDK; v0.17 replaced the starter's own FAT32 driver with it. Everything else is
exactly as downloaded.
