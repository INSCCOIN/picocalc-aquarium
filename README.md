# PicoCalc Ocean

Author: Thomas Dzubin (the PicoCalc Aquarium it grew from)    License: MIT
Version: see `VERSION` in [`aquarium_const.h`](aquarium_const.h)

A program for the ClockworkPi **PicoCalc** (Raspberry Pi Pico or Pico 2), also
buildable for Windows and Linux. A 2D side-view **ocean**, six screens wide and
two deep (1920 x 640 pixels). The world wraps round sideways, so there are no
walls: swim the view right long enough and you are back where you began. The
320 x 320 screen is a window on it that the arrow keys move.

The sea has a surface with waves and ripples and a sky above it, light that
fades with depth, a day that turns to dusk, night (stars, a moon, glowing
jellyfish and glowing motes) and dawn, a rolling sand floor, a current, and
marine snow drifting down. In it swim schools of sardines and chromis,
clownfish that keep to their anemones, blue and yellow tangs, angelfish,
butterflyfish, parrotfish, groupers, pufferfish that puff up when startled,
reef sharks, jellyfish, seahorses that hold on to kelp, moray eels that live in
the shipwreck, sea turtles, hermit crabs, blennies, snails and shrimp. The sea
floor has kelp, seagrass, sea fans, anemones, brain and branch coral, rocks, a
shipwreck and vents sending up bubbles, and it can be rearranged in **edit
mode**. You can **feed** the fish, **tap** the glass, and **follow** a fish or a
turtle. **Life mode** (off by default) adds hunger, growing up, young ones and
old age. See [`PLAN.md`](PLAN.md) for how it was built.

Only the tiles of the screen under something that moved are redrawn, so the
cost grows with how much moves. The tiles are 16 or 32 pixels (a setting), and
on the PicoCalc the second core sends one run of tiles to the LCD while the
first composes the next. The status box (`F4`) shows frames a second, tiles a
frame and milliseconds a frame, the tile size and the core, so the two can be
compared on the real screen.

## Screenshots

![The middle of the ocean](screenshots/middle.png)
![Further left](screenshots/left.png)
![Further right](screenshots/right.png)
![At the surface](screenshots/surface.png)
![At night](screenshots/night.png)
![Edit mode](screenshots/edit.png)
![Life mode](screenshots/life.png)

The splash panel and the settings pages:

![The splash panel](screenshots/splash.png)
![F1: sea life](screenshots/f1.png)
![F2: sounds](screenshots/f2.png)
![F3: the sea floor](screenshots/f3.png)
![F4: the world](screenshots/f4.png)

## Controls

| Key | Where | Does |
|---|---|---|
| any key except `ESC` and `L` | splash panel | starts with the default settings |
| `L` | splash panel | loads the settings (`OCEAN.CFG`), the layout (`OCEAN.LAY`), your pixel art (`OCEANART.TXT`) and the life state (`OCEAN.LIF`) from the SD card, then starts |
| `ESC` | splash panel | asks "LEAVE THE PROGRAM?"; `Y` leaves for the PicoCalc UF2 Loader menu |
| arrows | sea | move the view while held (this stops following) |
| `F` | sea | feed: a pinch of food over the view. At the surface it lands with ripples and a plink; fish swim to it, and what sinks to the sand is eaten by the crabs, snails and shrimp |
| `Space` | sea | tap the glass: fish dart away, pufferfish puff up, crabs hide in their shells, eels pull back, blennies hop off and seahorses let go |
| `C` | sea | follow the next fish or sea turtle (its name is shown); the view keeps it in a box in the middle |
| `X` | sea | stop following |
| `N` | sea | on to the next time of day (dusk, night, dawn, day) |
| `E` | sea | edit mode (see below) |
| `F1` `F2` `F3` `F4` | sea or splash | the settings pages: sea life, sounds, sea floor, the world |
| `Up` / `Down`, `Left` / `Right`, `Tab` | settings panel | pick the row, change the value, switch between count and detail |
| `Space` | sound page | play the chosen sound now |
| the page's own F key | settings panel | close and keep the changes for this run only |
| `Enter` | settings panel | close and save the settings (and, in life mode, the life state) to the SD card |
| `ESC` | settings panel | close and drop the changes |
| `ESC` | sea | back to the splash panel |
| `F5` | everywhere | save the screen as the next free `OCEA0001.BMP`, `OCEA0002.BMP` ... on the SD card |
| `~` | everywhere | reboot into BOOTSEL (USB drive) mode at once |

## The settings

Every kind of animal and of thing on the sea floor has a row with a **count**
and a **detail** level (1 to 3). Changes show at once. Nothing is read from the
card at start: press `L` on the splash panel.

- **F1, sea life:** sardines, chromis, clownfish, blue tang, yellow tang,
  angelfish, butterflyfish, parrotfish, groupers, pufferfish, reef sharks,
  jellyfish, seahorses, moray eels, sea turtles, hermit crabs, blennies,
  snails, shrimp.
- **F2, sounds:** vent bubbles, ocean surf, current swish, shrimp snaps, whale
  song, each on or off.
- **F3, the sea floor:** kelp, seagrass, sea fans, anemones, brain coral,
  branch coral, rocks, shipwreck, vents, bubbles. The count is how many of the
  layout's items of that kind are shown.
- **F4, the world:**
  - **Current** 0 (still) to 4.
  - **Day length** 5, 10 (the default), 30 or 60 minutes for a whole day, or
    **Hold**, which keeps the light where it is.
  - **Life mode** off or on.
  - **Marine snow** 0 to 64 motes (detail 2: some glow at night).
  - **Waves** on or off.
  - **Art style** Shapes, Sprites or Pixel (the default).
  - **Tile size** 16 or 32 pixels.
  - **Second core** on or off.
  - **Status box** on or off.
  - **Battery** on or off.

## The ocean

- **Light.** The water is lit from above. Each band of 20 rows is tinted by a
  table worked out once per change of light, darker and bluer with depth and
  darker still at night. Things that make their own light (glowing jellyfish,
  glowing motes, the moon and the stars) are drawn after the tint, so they
  shine in the dark.
- **Surface.** Waves roll along the surface line, and feeding or a turtle
  coming up to breathe sends out ripples. Above it is the sky: blue by day,
  orange at dusk and dawn, dark blue with stars and a moon at night.
- **Fish.**
  - Sardines and chromis swim in schools round a leader nobody sees.
  - Clownfish stay close to an anemone.
  - Sharks roam, and other fish keep out of their way.
  - Pufferfish puff up when startled and slowly go down again.
  - At night most fish slow down and rest low in the water.
  - Fish see food from a good way off and race to it.
- **Seahorses** hold on to a kelp stipe or seagrass blade and sway with it. Now
  and then they let go and drift upright to another.
- **Moray eels** live in the shipwreck's hole (under a rock if there is no
  wreck). They poke out and look round, sometimes lunge, and come out for food
  that sinks in front of them.
- **Sea turtles** cruise the open water with slow flipper strokes and now and
  then go up to the surface to breathe.
- **Hermit crabs** walk on the sand under borrowed shells. They walk to food
  that has sunk and hide in the shell when tapped.
- **Blennies** sit on rocks and brain coral, look about, and hop to another
  perch.
- **Snails and shrimp** crawl on the sand and go for sunken food. Shrimp dart
  when startled.

## Edit mode

`E` opens edit mode. A yellow marker stands on the sand; `Left` and `Right`
move it, and the view follows it.

- `Tab` (or `Up` and `Down`) picks a kind.
- `Enter` puts one at the marker.
- `Backspace` or `Del` takes away the nearest item (it is framed in red).
- `S` saves the layout to `OCEAN.LAY` on the SD card.
- `R` puts the starting layout back.
- `E` or `ESC` leaves.

The fish keep swimming while you edit.

## Life mode

Life mode is a light Tamagotchi, off by default so the calm ocean stays as it
is. Switch it on with the **Life mode** row on `F4`. A box at the top left then
shows how many fish there are, whether they are hungry, and a happiness bar.

- Fish get hungry slowly (about two hours from full to starving). Hungry fish
  look for food more eagerly; `F` feeds them.
- Feeding hungry fish makes the sea happier. Overfeeding full fish does not.
- Young fish are smaller and grow up over half an hour or more (counted
  while the program runs).
- When the sea is happy, a kind with two or more fish now and then has a young
  one.
- Fish grow old and, past their span (six hours or more of running time),
  can die. A starving fish can die too.
  The count of that kind goes down.
- Snails lay eggs that hatch into new snails.

Each event shows a notice. The state is saved to `OCEAN.LIF` with `Enter` on
the settings panel and every 10 minutes, and loaded with `L`. Time counts only
while the program runs.

## Pixel art

The **Pixel** art style draws some animals from hand-made pixel art:

- the clownfish, the blue and yellow tangs and the butterflyfish;
- the pufferfish, flat and puffed;
- the seahorse;
- the hermit crab;
- the sea turtle, in two flipper poses.

The pictures are in [`art_const.h`](art_const.h): one character per pixel, and
each picture has its own colours. The other animals are baked from their shapes
into sprites.

You can draw your own. Put an `OCEANART.TXT` in the root folder of the SD card
and press `L` on the splash panel. A picture there takes the place of the
built-in one with the same name (`CLOWNFISH`, `BLUE TANG`, `YELLOW TANG`,
`BUTTERFLYFISH`, `PUFFERFISH`, `PUFFERFISH BIG`, `SEAHORSE`, `HERMIT CRAB`,
`SEA TURTLE A`, `SEA TURTLE B`). The pictures face right:

```
# lines that start with # are notes
[CLOWNFISH]
o=255,125,25
k=25,20,20
w=255,255,255
..kkkk..
.kowwok.
kooowook
.kowwok.
..kkkk..
```

Each colour line is a key, `=`, and red, green and blue (0 to 255). Then come
the rows, all the same length; `.` is nothing. The file can hold up to 16
pictures in 8 KB, each up to 96 x 44 pixels.

## Sound

Everything is synthesized as it is needed and sent to the two speakers through
PWM with DMA. Each kind can be switched on or off on `F2`, where `Space` plays
the chosen one. On the PC builds there is no sound yet.

| Row | What you hear |
|---|---|
| Vent bubbles | a soft rising "bloop" as a bubble leaves a vent and a "pip" as it pops at the surface; feeding lands with a few plinks |
| Ocean surf | a soft hiss that swells and falls like waves |
| Current swish | a whoosh that follows the current |
| Shrimp snaps | a crackle of clicks every few seconds (when there are shrimp) |
| Whale song | now and then, a whale sings far off: a few long notes that fade in and glide up or down |

## Files

```
aquarium.c                 main loop, keys, notices, status box
aquarium_const.h           every constant: version, colours, geometry, timing, tables
world.h, fixmath.h         wrap-round helpers, random numbers, integer maths
render.c, render.h         the dirty-tile screen, world coordinates, the drawing calls
tank.c, tank.h             the sea: sky, surface, water, sand, current, bubbles, the view, following
light.c, light.h           the day and the light with depth
fish.c, fish.h             the fish: schools, reef fish, sharks, pufferfish, life
critters.c, critters.h     seahorses, moray eels, sea turtles, hermit crabs, blennies
dwellers.c, dwellers.h     snails (and their eggs) and shrimp
jellies.c, jellies.h       the jellyfish
plants.c, plants.h         kelp, seagrass, sea fans, anemones
decor.c, decor.h           rocks, brain and branch coral, the shipwreck, vents
layout.c, layout.h         what stands where on the sea floor, and its file
edit.c, edit.h             edit mode
food.c, food.h             the food
motes.c, motes.h           marine snow
life.c, life.h             life mode
art.c, art.h, art_const.h  hand-made pixel art and OCEANART.TXT
sprite.c, sprite.h         baked pictures of the animals
settings.c, settings.h     the settings and their file
panel.c, panel.h           the settings panel
sound.c, sound.h           the sounds, synthesized
snapshot.c, snapshot.h     the F5 screen snapshot (BMP file)
battery.c, battery.h       the battery indicator
platform.h                 the whole interface to the machine
platform_pico.c            the Pico SDK side: clock, SD card, sound, second core
platform_starter.c         display, keyboard and font through the starter drivers
desktop/                   the SDL2 build for Windows and Linux
.github/workflows/         CI: builds all four and attaches them to releases
picocalc-text-starter-main/ vendored driver layer (see License; do not edit)
```

## Building

### Ready-made builds

Every push to `main` is built by GitHub Actions
([`.github/workflows/build.yml`](.github/workflows/build.yml)) for the RP2040,
the RP2350, Linux and Windows; the four files are kept with the run. Pushing a
tag that starts with `v` (for example `v0.02A`) also makes a GitHub release with
the four files attached.

### With the Raspberry Pi Pico VS Code extension (easiest)

Open this folder, pick the board (Pico or Pico 2) and press Compile.

### From a terminal

Set `PICO_SDK_PATH` to your Pico SDK checkout (SDK 2.2.0), then:

```bash
cmake -B build-rp2350 -G Ninja -DPICO_BOARD=pico2
ninja -C build-rp2350
```

For a Pico or Pico W use `-DPICO_BOARD=pico` or `-DPICO_BOARD=pico_w`. The
result is **`ocean-RP2350.uf2`** (or `ocean-RP2040.uf2`), also copied to this
folder.

### On Windows

A small SDL2 layer in [`desktop/`](desktop/) stands in for the PicoCalc's LCD,
keyboard and audio drivers. From an MSYS2 UCRT64 shell with SDL2 installed:

```bash
cmake -S desktop -B build-windows -G Ninja
ninja -C build-windows
```

The result is **`ocean-Windows.exe`** in this folder (SDL2 is linked
statically, so it is a single file). The PC keyboard takes the place of the
PicoCalc's, and `~` closes the program.

### Linux

With the SDL2 development package installed (for example `libsdl2-dev`):

```bash
cmake -S desktop -B build-linux
cmake --build build-linux
```

The result is **`ocean-Linux`** plus **`libSDL2-2.0.so.0`** in this folder.
Keep the two files together; the executable finds the library beside itself.

## Flashing

Hold BOOTSEL while powering the PicoCalc on, or press `~` in the program. A
drive named `RPI-RP2` appears; copy the `.uf2` file onto it.

## License

This project's own code and docs (the `.c` and `.h` files outside
`picocalc-text-starter-main/`, the build files, this `README.md`) are released under the MIT License, see [`LICENSE`](LICENSE).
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
