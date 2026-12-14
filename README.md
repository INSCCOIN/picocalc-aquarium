# PicoCalc Ocean

Author: Thomas Dzubin (the PicoCalc Aquarium it grew from)    License: MIT
Version: see `VERSION` in [`aquarium_const.h`](aquarium_const.h)

A program for the ClockworkPi **PicoCalc** (Raspberry Pi Pico or Pico 2), also
buildable for Windows and Linux. A 2D side-view **ocean**, six screens wide and
three deep (1920 x 960 pixels), with a trench that falls into a dark zone. The world wraps round sideways, so there are no
walls: swim the view right long enough and you are back where you began. The
320 x 320 screen is a window on it that the arrow keys move, and it can
**zoom** out to 50% (a 640 x 640 piece of the sea) or in to 200% and 400%.

The sea has a surface with waves and ripples and a sky above it, light that
fades with depth, a day that turns to dusk, night (stars, a moon that goes
from new to full and back over the nights, glowing jellyfish and glowing
motes) and dawn, **weather** (rain that dimples the surface, storms with big
waves, lightning and stirred-up sand), a rolling sand floor where crabs and
blennies leave **tracks** that fade, a current, and marine snow drifting
down. In it swim schools of sardines and chromis that **part round a shark**
and close up again behind it, clownfish that keep to their anemones, blue and
yellow tangs, angelfish, butterflyfish, parrotfish, groupers, pufferfish that
puff up when startled, lionfish, moorish idols, barracudas, triggerfish, reef
sharks, jellyfish, seahorses that hold on to kelp, moray eels that live in the
shipwreck, sea turtles that brush the floor in puffs of sand, hermit crabs,
blennies, snails and shrimp, and four small reef fish: royal grammas,
mandarinfish, flame hawkfish that perch on the floor, and cleaner wrasses
that visit the groupers and parrotfish. Down in the trench's dark zone,
lanternfish shine with rows of lights, anglerfish wait with glowing lures,
glowing siphonophores drift, a giant squid patrols now and then, black
smokers stand among tube worms and a whale's skeleton lies on the floor.
The year turns through **seasons** (manta rays in summer, a whale passing
far off in winter), and on **coral spawning** nights the corals release
clouds of glowing specks. The sea floor has
kelp, seagrass, sea fans, anemones, brain and branch coral, rocks, **caves**
where fish shelter at night, a shipwreck and vents sending up bubbles, and it
can be rearranged in **edit mode**. **Themes** change the colours of the water,
sand, rock and sky; five are built in and you can write your own. You can **feed** the fish, **tap** the glass, and **follow** a fish or a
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
![The trench and its dark zone](screenshots/trench.png)
![A storm](screenshots/storm.png)
![Fish sheltering in caves at night](screenshots/caves.png)
![The five built-in themes](screenshots/themes.png)
![Zoomed out to 50%](screenshots/zoom-out.png)
![Zoomed in to 200%](screenshots/zoom-in.png)
![A manta ray in summer](screenshots/manta.png)
![A whale passing far off](screenshots/whale.png)
![The giant squid, siphonophores and a black smoker](screenshots/squid.png)
![Coral spawning night](screenshots/spawning.png)
![The four seasons](screenshots/seasons.png)
![The four new reef fish](screenshots/newfish.png)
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
| `L` | splash panel | loads the settings (`OCEAN.CFG`), the layout (`OCEAN.LAY`), your pixel art (`OCEANART.TXT`), your themes (`OCEANTHM.TXT`) and the life state (`OCEAN.LIF`) from the SD card, then starts |
| `ESC` | splash panel | asks "LEAVE THE PROGRAM?"; `Y` leaves for the PicoCalc UF2 Loader menu |
| arrows | sea | move the view while held (this stops following) |
| `F` | sea | feed: a pinch of food over the view. At the surface it lands with ripples and a plink; fish swim to it, and what sinks to the sand is eaten by the crabs, snails and shrimp |
| `Space` | sea | tap the glass: fish dart away, pufferfish puff up, crabs hide in their shells, eels pull back, blennies hop off and seahorses let go |
| `C` | sea | follow the next fish or sea turtle (its name is shown); the view keeps it in a box in the middle |
| `X` | sea | stop following |
| `+` or `=` or `Z` | sea | zoom in: 50%, 100%, 200%, 400% (about the middle of the view) |
| `-` or `Shift`-`Z` | sea | zoom out |
| `N` | sea | on to the next time of day (dusk, night, dawn, day) |
| `W` | sea | on to the next weather: clear, auto, rain, storm |
| `T` | sea | on to the next theme |
| `S` | sea | on to the next season setting: off, auto, spring, summer, autumn, winter |
| `V` | sea | call a visitor now: a manta ray, a whale, then the giant squid (in the trench) |
| `K` | sea | write all the themes to `OCEANTHM.TXT` on the SD card, to copy and change |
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
  lionfish, moorish idols, barracudas, triggerfish, royal grammas,
  mandarinfish, flame hawkfish, cleaner wrasses, lanternfish, anglerfish,
  siphonophores (0 to 4), **Visitors** (the mantas, whales, giant squid,
  black smokers and whale fall, on or off), jellyfish, seahorses, moray
  eels, sea turtles, hermit crabs, blennies, snails, shrimp. Up to 170 fish
  at once.
- **F2, sounds:** vent bubbles, ocean surf, current swish, shrimp snaps, whale
  song, each on or off.
- **F3, the sea floor:** kelp, seagrass, sea fans, anemones, brain coral,
  branch coral, rocks, shipwreck, caves, vents, bubbles. The count is how many of the
  layout's items of that kind are shown.
- **F4, the world:**
  - **Current** 0 (still) to 4.
  - **Day length** 5, 10 (the default), 30 or 60 minutes for a whole day, or
    **Hold**, which keeps the light where it is.
  - **Weather** Clear, Auto (the default: it changes by itself every few
    minutes), Rain or Storm.
  - **Seasons** Off, Auto (the default: a season every 7 days), or held at
    Spring, Summer, Autumn or Winter.
  - **Coral spawning** Off, Full moon (the default) or Nightly.
  - **Theme** Ocean, Tropical, Kelp Forest, Arctic, Twilight, or one of
    yours from `OCEANTHM.TXT`.
  - **Power** Full (the default), Saver (draws about 15 frames a second and
    sleeps in between: the sea moves at the same pace, a little less
    smoothly, for longer battery life) or Auto (Saver when the PicoCalc is
    on battery and not charging).
  - **Motion** Full or Calm (no lightning flashes, gentler waves in storms),
    for anyone who finds flashing or busy motion uncomfortable.
  - **Life mode** off or on.
  - **Marine snow** 0 to 64 motes (detail 2: some glow at night).
  - **Waves** on or off.
  - **Art style** Shapes, Sprites or Pixel (the default).
  - **Tile size** 16 or 32 pixels.
  - **Second core** on or off.
  - **Status box** on or off.
  - **Battery** on or off.

## The ocean

- **Seasons.** With Seasons on Auto the year moves on a season every 7
  days. Spring tints the water green and fills it with plankton (more marine
  snow); summer is clear; autumn is amber; winter is cold and blue with less
  snow. Each change is announced.
- **Visitors.** Every minute or two a big visitor may pass: manta rays
  gliding through the open water in summer (sometimes in spring), the dark
  shape of a whale far off behind the reef in winter (sometimes in autumn),
  either when Seasons is off. A giant squid comes to patrol the trench every
  few minutes. Siphonophores, long chains of glowing beads, drift in the dark
  zone; the vents down there are black smokers, ringed with red-plumed tube
  worms and pouring out dark smoke; and the bones of a whale lie on the
  trench floor. `V` calls one by at once.
- **Coral spawning.** On the full-moon night (or every night, if set), the
  brain and branch corals near the view let go glowing pink, white and
  orange specks that rise slowly to the surface, and "CORAL SPAWNING
  TONIGHT" is announced. Press `N` until night to see it.
- **Zoom.** At 50% each screen pixel is the average of four of the world's,
  so the whole reef fits on the screen; at 200% and 400% each world pixel is
  drawn as a block. The panels and boxes stay their usual size. Following,
  panning and feeding all work at any zoom; panning keeps the same speed on
  the screen. Zoomed out, the screen has four times as much to draw, so it
  runs slower.
- **Light.** The water is lit from above. Each band of 20 rows is tinted by a
  table worked out once per change of light, darker and bluer with depth and
  darker still at night. Things that make their own light (glowing jellyfish,
  glowing motes, the moon and the stars) are drawn after the tint, so they
  shine in the dark.
- **Surface.** Waves roll along the surface line, and feeding or a turtle
  coming up to breathe sends out ripples. Above it is the sky: blue by day,
  orange at dusk and dawn, dark blue with stars and a moon at night. The
  moon waxes from a crescent to full and wanes again, a phase a night.
- **Weather.** Rain falls through the sky and dimples the surface; the light
  dims under the clouds. A storm brings heavier rain, waves two or three
  times as high, a stronger current, flashes of lightning, and puffs of sand
  stirred up from the floor. On **Auto** the weather changes by itself.
- **The trench.** Right of the reef the floor falls away down rock walls to a
  floor three screens down. Below about two screens the light is nearly gone:
  only things that glow are bright there.
- **Sand.** Hermit crabs leave little footprints and blennies a scuff where
  they land; they fade over about a minute. A sea turtle now and then glides
  down to brush the floor and raises puffs of sand.
- **Caves.** Rock arches and overhangs stand on the floor. At night about half
  of the reef fish go to the nearest one and rest in its hollow.
- **Fish.**
  - Sardines and chromis swim in schools round a leader nobody sees.
  - Clownfish stay close to an anemone.
  - Sharks roam, and other fish keep out of their way. A school does not
    scatter: it parts round the shark, each fish moving out of its path, and
    closes up again once the shark has gone by.
  - Lionfish hang near the reef under a crown of striped spines; moorish
    idols trail a long white banner; barracudas cruise the open water;
    triggerfish busy themselves over the sand.
  - In the trench, schools of lanternfish twinkle with rows of lights, and
    anglerfish wait near the floor with a pulsing lure.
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

- `Tab` (or `Up` and `Down`) picks a kind (caves are one).
- `Enter` puts one at the marker.
- `Backspace` or `Del` takes away the nearest item (it is framed in red).
- `S` saves the layout to `OCEAN.LAY` on the SD card.
- `R` puts the starting layout back.
- `E` or `ESC` leaves.

Edit mode works at 100%: if the view is zoomed, `E` puts it back to 100%.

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
- the sea turtle, in two flipper poses;
- the royal gramma, the mandarinfish, the flame hawkfish and the cleaner
  wrasse.

The pictures are in [`art_const.h`](art_const.h): one character per pixel, and
each picture has its own colours. The other animals are baked from their shapes
into sprites.

You can draw your own. Put an `OCEANART.TXT` in the root folder of the SD card
and press `L` on the splash panel. A picture there takes the place of the
built-in one with the same name (`CLOWNFISH`, `BLUE TANG`, `YELLOW TANG`,
`BUTTERFLYFISH`, `PUFFERFISH`, `PUFFERFISH BIG`, `SEAHORSE`, `HERMIT CRAB`,
`SEA TURTLE A`, `SEA TURTLE B`, `ROYAL GRAMMA`, `MANDARINFISH`,
`FLAME HAWKFISH`, `CLEANER WRASSE`). The pictures face right:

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

## Themes

A theme sets the colours of the water (at the top, at the reef's depth and
in the deep), the sand, the rock and the sky by day. Five are built in:
**Ocean**, **Tropical**, **Kelp Forest** (which also fills in the kelp and
seagrass), **Arctic** and **Twilight**. `T` goes to the next one; the
**Theme** row on `F4` picks one too.

`K` writes them all to `OCEANTHM.TXT` on the SD card. Copy a section, give it
a new name and change it, then press `L` on the splash panel to load it:

```
# lines that start with # are notes
[MY LAGOON]
WATER TOP=90,225,230
WATER BOTTOM=20,140,180
WATER DEEP=8,40,80
SAND=245,235,205
SAND DARK=220,205,170
ROCK=150,140,125
SKY=140,215,255
KELP=10
```

Colours are red, green and blue (0 to 255); a colour left out keeps the
Ocean theme's. Any other `NAME=number` line sets the setting of that name, as
the panels show it (`KELP`, `SEA FANS`, `SARDINES`, `WEATHER` and so on), when
the theme is chosen. The file can hold three themes of your own; a section
named like a built-in one is skipped.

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
render.c, render.h         the dirty-tile screen, world coordinates, zoom, the drawing calls
tank.c, tank.h             the sea: sky, moon, surface, water, sand, the trench, current, bubbles, the view, following
light.c, light.h           the day, the light with depth, clouds and lightning
weather.c, weather.h       rain and storms
seasons.c, seasons.h       the seasons and coral spawning
visitors.c, visitors.h     mantas, whales, the giant squid, siphonophores, black smokers, the whale fall
sand.c, sand.h             tracks in the sand and puffs of sand
theme.c, theme.h           themes and OCEANTHM.TXT
fish.c, fish.h             the fish: schools, reef fish, sharks, pufferfish, the deep, caves at night, life
critters.c, critters.h     seahorses, moray eels, sea turtles, hermit crabs, blennies
dwellers.c, dwellers.h     snails (and their eggs) and shrimp
jellies.c, jellies.h       the jellyfish
plants.c, plants.h         kelp, seagrass, sea fans, anemones
decor.c, decor.h           rocks, brain and branch coral, the shipwreck, vents, caves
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
