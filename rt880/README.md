# WaveX RT-880 — host skeleton

This directory is an independent starting point for the RT-880 target. It does not share source files, startup code, linker scripts, or build flags with the UV-32 firmware under `src/`.

## Current scope

- Portable C11 application state, VFO, channel memories, menu, and radio view model.
- Versioned host-side configuration file and bounded in-memory diagnostic history.
- A versioned Hardware Abstraction Layer (HAL) contract for lifecycle, display presentation, input events, key/value storage, and optional receive-side radio tuning/status.
- Deterministic host HAL stub and mock-based interface tests.
- Native desktop executable and host-side unit tests.
- No MCU assumptions, register access, physical peripheral driver, bootloader code, or firmware image.

The host program is a development harness only. It is not firmware and cannot be flashed to a radio. The HAL is an interface contract, not evidence that the RT-880 hardware is identified or supported.

## Build and run

Requires CMake 3.16+ and a C11 compiler (for example GCC or Clang):

```sh
cmake -S rt880 -B build/rt880-host
cmake --build build/rt880-host
ctest --test-dir build/rt880-host --output-on-failure
./build/rt880-host/wavex_rt880_host
```

## Host controls

- In VFO: `u` / `d` tune the software VFO; `c` opens channel view; `m` opens the menu.
- In channel view: `n` / `p` select memories; `v` returns to VFO.
- `e` opens memory management; `l` displays diagnostics; `q` exits.
- Menu actions include VFO, channels, memory management, simulated scan, brightness, and theme.
- Brightness and theme are software settings only. Configuration is stored in `wavex_rt880.cfg` in the current working directory; this is desktop-file persistence, not radio flash/EEPROM.
- Diagnostics are a 64-entry RAM ring buffer, cleared at launch; they are not persistent audit storage.
- Memory manager commands: `a|Name|433.500000|12500`, `u|2|Name modifie|446.006250|12500`, `d|2`, `s|2`, `q`. Frequency is MHz (400–480); step is Hz; names are limited to 15 characters.

## HAL contract

`wavex_hal_t` carries an ABI version, structure size, capability flags, opaque context, and callbacks. Required callbacks cover start/stop, display, input, and storage. Radio tune/status callbacks are optional and must both be present when `WAVEX_HAL_CAP_RADIO_TUNE` is advertised. The host stub stores the last rendered view in RAM, returns no input events, and explicitly reports storage as unsupported. It does not connect to `main_host.c` as a physical device backend.

The HAL intentionally has **no transmit, PTT, RF power, or modulation API**. Radio tuning is only an optional receive-side interface contract; the host stub does not implement it. A future target backend must be written only after the MCU, PCB revision, display controller/bus, radio IC, audio path, keypad wiring, storage, flash layout, and recovery method are confirmed.

## Safety and integration policy

The RT-880 hardware is not yet identified. Do not infer pinouts, buses, registers, RF capabilities, or flash layout. Keep PTT inactive at boot in any future hardware work, default to receive-only validation, and enter a safe state on errors. Do not modify the UV-32 build files to integrate this target. Do not copy third-party firmware code unless its licence permits the intended use.
