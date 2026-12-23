# WaveX RT-880 — host skeleton

This directory is an independent starting point for the RT-880 target. It does not share source files, startup code, linker scripts, or build flags with the UV-32 firmware under `src/`.

## Current scope

- Portable C11 application state and event handling.
- Hardware-independent VFO frequency and tuning-step service with range checks.
- Fixed-capacity channel memory manager (32 entries), with names, frequency, tuning step, add/edit/delete operations, and circular selection.
- Hardware-independent radio state facade connecting VFO tuning, channel selection/editing, and a compact UI view model.
- A native desktop executable for exercising the UI state machine.
- Versioned host-side configuration file preserving display preferences and up to 32 channel memories across launches, with strict validation and temporary-file replacement.
- Bounded diagnostic event history (64 records) with sequence numbers, severity, event identifiers, and numeric context; old entries are overwritten when the ring buffer fills.
- Host-side unit tests for application state, menu navigation/actions, VFO boundaries, channel memory operations, VFO/channel integration, configuration persistence/validation, and diagnostic ring-buffer behavior.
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

- In VFO: `u` / `d` tune up/down; `c` opens channel view; `m` opens the menu.
- In channel view: `n` / `p` select the next/previous memory; `v` returns to VFO.
- `e` opens the memory manager from either screen; `l` displays the diagnostic event history; `q` exits.
- `m` opens the hierarchical menu. Under Radio: `VFO`, `Channels`, `Manage memories`, and `Scan`. Under Display: `Brightness` (1–10) and `Theme` (toggles light/dark). Selecting a menu action closes the menu automatically.
- Brightness and theme are currently host-side software settings only; they do not control a physical display.
- The diagnostic history records startup/configuration outcomes, VFO tuning, memory add/edit/delete/select operations, menu actions, scan toggles, and display changes. It is an in-memory ring buffer and is cleared on each launch; it is intended for interactive debugging, not persistent audit storage. Values identify the affected index, direction, action or setting, not a timestamp.
- On startup, the host harness loads `wavex_rt880.cfg` from its current working directory. If no valid file exists, it starts with three demonstration memories and default display preferences. On normal exit (`q` or end of input), it saves the current memories, selected memory, brightness, and theme. The file format is versioned (`WAVEX_RT880_CONFIG 1`); invalid files are rejected as a whole rather than partially applied. This is desktop-file persistence only, not RT-880 flash/EEPROM support.
- In the memory manager, enter pipe-separated commands:
  - `a|Name|433.500000|12500` adds a memory.
  - `u|2|Name modifie|446.006250|12500` updates memory 2.
  - `d|2` deletes memory 2; `s|2` selects memory 2; `q` closes the manager.
- Frequency is entered in MHz (400–480 MHz); step is entered in Hz. Names are limited to 15 characters.

## Safety and hardware policy

The RT-880 MCU, PCB revision, display controller and bus, radio IC, audio path, keypad wiring, storage, flash layout, and boot/recovery method are not yet confirmed. Hardware-specific implementation must wait for that identification.

The VFO stores a receive/display tuning frequency only; it has no transmit-frequency or PTT interface. Transmit is deliberately absent from this skeleton. Future RF work must default to receive-only tests, keep PTT inactive at boot, validate transmit frequency and regional limits, and enter a safe state on errors.

Do not modify the UV-32 build files to integrate this target. Do not copy code from third-party firmware repositories unless its licence explicitly permits the intended use.
