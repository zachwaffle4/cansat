cmake_minimum_required(VERSION 4.1)

# initialize pico-sdk from GIT
# (note this can come from environment, CMake cache etc)
set(PICO_SDK_FETCH_FROM_GIT on)

# pico_sdk_import.cmake is a single file copied from this SDK
# note: this must happen before project()
include(pico_sdk_import.cmake)

project(cansat LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)

pico_sdk_init()

add_library(can2040_driver STATIC
    thirdparty/can2040/can2040.c
)

target_include_directories(can2040_driver PUBLIC
    thirdparty/can2040
)
target_link_libraries(can2040_driver PRIVATE
    hardware_pio
    hardware_dma
    hardware_irq
    hardware_clocks
)

add_library(cansat_core STATIC
    lib/cansat.cpp
    lib/message.cpp
)
target_include_directories(cansat_core PUBLIC
    include
)
target_link_libraries(cansat_core PUBLIC
    can2040_driver
)

add_executable(cansat
    src/main.cpp
)

target_link_libraries(cansat PRIVATE
    cansat_core
    pico_stdlib
)
