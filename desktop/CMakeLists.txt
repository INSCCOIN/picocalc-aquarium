# PicoCalc Ocean - desktop (SDL2) build for Windows and Linux, by Thomas Dzubin.
#
# Builds the same aquarium.c as the firmware. Instead of the PicoCalc drivers it
# links the small SDL2 shim in this folder, which re-implements the
# picocalc-text-starter driver API (lcd / audio / south-bridge keyboard, by
# Blair Leduc) - see shim.h. The vendored starter's headers and fonts are used
# as-is. The shared build logic (SDL2, output names, copying the result) is in
# shim_desktop.cmake.
#
# Build on Windows (MSYS2 UCRT64 shell with SDL2 installed):
#     cmake -S desktop -B build-windows -G Ninja
#     ninja -C build-windows
# Output: ocean-Windows.exe, copied to the top-level project folder. SDL2 is
# linked statically, so it is one self-contained file.
#
# Build on Linux (needs the SDL2 development package, e.g. libsdl2-dev):
#     cmake -S desktop -B build-linux
#     cmake --build build-linux
# Output: ocean-Linux, copied to the top-level project folder together with
# libSDL2-2.0.so.0 (SDL2 is NOT linked in statically on Linux, so keep the two
# files side by side; the executable finds the library through an $ORIGIN
# run-path).

cmake_minimum_required(VERSION 3.13)

project(picocalc-aquarium-desktop C)

set(CMAKE_C_STANDARD 11)

get_filename_component(TOP ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
set(STARTER ${TOP}/picocalc-text-starter-main)

# Shared build logic (SDL2, output names, copying the result to the top level).
include(${CMAKE_CURRENT_LIST_DIR}/shim_desktop.cmake)

picocalc_desktop_app(
    NAME     ocean
    TITLE    "PicoCalc Ocean"
    SOURCES
        ${TOP}/aquarium.c
        ${TOP}/render.c
        ${TOP}/tank.c
        ${TOP}/fish.c
        ${TOP}/plants.c
        ${TOP}/decor.c
        ${TOP}/dwellers.c
        ${TOP}/jellies.c
        ${TOP}/sprite.c
        ${TOP}/light.c
        ${TOP}/motes.c
        ${TOP}/sand.c
        ${TOP}/weather.c
        ${TOP}/seasons.c
        ${TOP}/visitors.c
        ${TOP}/theme.c
        ${TOP}/food.c
        ${TOP}/layout.c
        ${TOP}/critters.c
        ${TOP}/life.c
        ${TOP}/art.c
        ${TOP}/edit.c
        ${TOP}/battery.c
        ${TOP}/settings.c
        ${TOP}/panel.c
        ${TOP}/sound.c
        ${TOP}/snapshot.c
        ${TOP}/platform_starter.c
        ${CMAKE_CURRENT_LIST_DIR}/platform_desktop.c
        ${STARTER}/drivers/font-8x10.c
        ${STARTER}/drivers/font-5x10.c
    INCLUDES
        ${TOP}
        ${STARTER}/drivers
)
