# cansat

Small RP2040 CAN bus example using [can2040](https://github.com/KevinOConnor/can2040) with a C++ wrapper.

## What is here

- `thirdparty/can2040/`: upstream CAN driver (C)
- `include/`: C++ wrapper headers 
- `lib/`: C++ wrapper implementation
- `src/`: example use

## Build

This project uses Pico SDK (automatically fetched by CMAke) and requires an ARM GCC toolchain (`arm-none-eabi-gcc`).

- CAN timing, GPIO pins, and example behavior are in `src/main.cpp`.
- If CMake cannot find the cross-compiler, set `PICO_TOOLCHAIN_PATH` when configuring.

```bash
cmake -S . -B cmake-build-debug -G Ninja
cmake --build cmake-build-debug
```

## Run/Flash

Build output includes firmware artifacts in `cmake-build-debug/` (for example `.uf2`).
Flash the generated UF2 to your RP2040/RP2350 board in BOOTSEL mode.
