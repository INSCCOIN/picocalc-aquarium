# PicoCalc Ocean, grown from the PicoCalc Aquarium (by Thomas Dzubin)
#
# Reuses the drivers from ./picocalc-text-starter-main (lcd, southbridge, SD card),
# which is picocalc-text-starter by Blair Leduc, plus the Raspberry Pi Pico SDK.
# Build it with the Raspberry Pi Pico VS Code extension, or from a terminal that
# has PICO_SDK_PATH set (see README.md).

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
# set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in the Pico SDK (must be before project())
include(pico_sdk_import.cmake)

project(picocalc-aquarium C CXX ASM)

pico_sdk_init()

# Location of the picocalc-text-starter drivers we build against
set(STARTER ${CMAKE_CURRENT_LIST_DIR}/picocalc-text-starter-main)

# ChaN's FatFs (http://elm-chan.org/fsw/ff/) for the SD card, which keeps the
# settings. The Pico SDK carries a copy for TinyUSB. ff.h includes "ffconf.h"
# from its own directory, so the sources are copied into the build tree beside
# the starter's drivers/fatfs/ffconf.h rather than compiled in place (which
# would find TinyUSB's configuration).
set(FATFS_SRC ${PICO_SDK_PATH}/lib/tinyusb/lib/fatfs/source)
set(FATFS_DIR ${CMAKE_BINARY_DIR}/fatfs)
foreach(f ff.c ff.h ffunicode.c diskio.h)
    if (NOT EXISTS ${FATFS_SRC}/${f})
        message(FATAL_ERROR "FatFs ${f} not found in ${FATFS_SRC}")
    endif()
    configure_file(${FATFS_SRC}/${f} ${FATFS_DIR}/${f} COPYONLY)
endforeach()
configure_file(${STARTER}/drivers/fatfs/ffconf.h ${FATFS_DIR}/ffconf.h COPYONLY)

add_library(fatfs STATIC
    ${FATFS_DIR}/ff.c
    ${FATFS_DIR}/ffunicode.c
)
target_include_directories(fatfs PUBLIC ${FATFS_DIR})

add_executable(picocalc-aquarium
    aquarium.c
    render.c
    tank.c
    fish.c
    plants.c
    decor.c
    dwellers.c
    jellies.c
    sprite.c
    light.c
    motes.c
    sand.c
    weather.c
    seasons.c
    visitors.c
    theme.c
    food.c
    layout.c
    critters.c
    life.c
    art.c
    edit.c
    battery.c
    settings.c
    panel.c
    sound.c
    snapshot.c
    platform_pico.c
    platform_starter.c
    ${STARTER}/drivers/lcd.c
    ${STARTER}/drivers/southbridge.c
    ${STARTER}/drivers/diskio.c
    ${STARTER}/drivers/filesystem.c
    ${STARTER}/drivers/sdcard.c
    ${STARTER}/drivers/font-8x10.c
    ${STARTER}/drivers/font-5x10.c
)

pico_set_program_name(picocalc-aquarium "picocalc-ocean")

# The program version comes from the VERSION line in aquarium_const.h, so it is
# written down in one place only (a change there re-runs CMake).
file(STRINGS ${CMAKE_CURRENT_LIST_DIR}/aquarium_const.h VERSION_LINE
     REGEX "^#define VERSION ")
string(REGEX REPLACE "^#define VERSION \"V?([^\"]*)\".*" "\\1" PROGRAM_VERSION "${VERSION_LINE}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/aquarium_const.h)
pico_set_program_version(picocalc-aquarium "${PROGRAM_VERSION}")

# No serial console needed; keep USB free so ~ -> BOOTSEL is clean
pico_enable_stdio_uart(picocalc-aquarium 0)
pico_enable_stdio_usb(picocalc-aquarium 0)

target_compile_options(picocalc-aquarium PRIVATE -Wall)

target_include_directories(picocalc-aquarium PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
    ${STARTER}/drivers
    ${STARTER}/third_party/picocalc-shell
)

target_link_libraries(picocalc-aquarium
    pico_stdlib
    pico_multicore
    fatfs
    hardware_gpio
    hardware_pwm
    hardware_dma
    hardware_i2c
    hardware_spi
    hardware_pio
    hardware_clocks
    hardware_watchdog
)

# The PicoCalc shell's clock, for file dates, is in the RP2350's always-on
# timer (POWMAN). The RP2040 has none, and its files are left undated.
if (TARGET hardware_powman)
    target_link_libraries(picocalc-aquarium hardware_powman)
endif()

# The chip is part of every output file name (ocean-RP2040.uf2 /
# ocean-RP2350.uf2, and the matching .elf/.bin/.hex), so a downloaded file
# always says which board it was built for.
if(PICO_PLATFORM MATCHES "^rp2040")
    set(CHIP_NAME RP2040)
elseif(PICO_PLATFORM MATCHES "^rp2350")
    set(CHIP_NAME RP2350)
else()
    set(CHIP_NAME ${PICO_PLATFORM})
endif()
set_target_properties(picocalc-aquarium PROPERTIES OUTPUT_NAME ocean-${CHIP_NAME})

pico_add_extra_outputs(picocalc-aquarium)

# Copy the finished .uf2 (same name) to the top-level project folder, so the
# RP2040 and RP2350 builds can sit side by side.
add_custom_command(TARGET picocalc-aquarium POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
            $<TARGET_FILE_DIR:picocalc-aquarium>/$<TARGET_FILE_BASE_NAME:picocalc-aquarium>.uf2
            ${CMAKE_CURRENT_LIST_DIR}/
)
