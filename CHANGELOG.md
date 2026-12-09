# Changelog

All notable changes to PicoCalc Aquarium.
Format loosely follows [Keep a Changelog](https://keepachangelog.com/);
the version here matches the `VERSION` define in `aquarium_const.h`.

## [Unreleased]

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
