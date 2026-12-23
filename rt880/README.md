# WaveX RT-880 — host skeleton

This directory is an independent starting point for the RT-880 target. It does not share source files, startup code, linker scripts, or build flags with the UV-32 firmware under `src/`.

## Current scope

- Portable C11 application state and event handling.
- Hardware-independent VFO frequency and tuning-step service with range checks.
- Fixed-capacity channel memory manager (32 entries), with names, frequency, tuning step, editing, and circular selection.
- Hardware-independent radio state facade connecting VFO tuning, channel selection/editing, and a compact UI view model.
- A native desktop executable for exercising the UI state machine.
- Host-side unit tests for application state, menu navigation, VFO boundaries, channel memory operations, and VFO/channel integration.
- No MCU assumptions, register access, RF driver, display driver, bootloader code, or firmware image.

The host program is a development harness only. It is not firmware and cannot be flashed to a radio.

## Build and run

Requires CMake 3.16+ and a C11 compiler (for example GCC or Clang):

```sh
cmake -S rt880 -B build/rt880-host
cmake --build build/rt880-host
ctest --test-dir build/rt880-host --output-on-failure
./build/rt880-host/wavex_rt880_host
```

On Windows, run the generated `wavex_rt880_host.exe` from the build directory.

## Controls in the host harness

- `n`: next screen
- `p`: previous screen
- `s`: select / enter
- `b`: back
- `q`: quit

## Safety and hardware policy

The RT-880 MCU, PCB revision, display controller and bus, radio IC, audio path, keypad wiring, storage, flash layout, and boot/recovery method are not yet confirmed. Hardware-specific implementation must wait for that identification.

The VFO stores a receive/display tuning frequency only; it has no transmit-frequency or PTT interface. Transmit is deliberately absent from this skeleton. Future RF work must default to receive-only tests, keep PTT inactive at boot, validate transmit frequency and regional limits, and enter a safe state on errors.

Do not modify the UV-32 build files to integrate this target. Do not copy code from third-party firmware repositories unless its licence explicitly permits the intended use.
