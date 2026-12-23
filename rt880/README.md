# WaveX RT-880 — host skeleton

This directory is an independent starting point for the RT-880 target. It does not share source files, startup code, linker scripts, or build flags with the UV-32 firmware under `src/`.

## Current scope

- Portable C11 radio model (VFO, channel memories, and radio view), menu navigation, and a separately tested standalone navigation-state prototype.
- Versioned configuration serialization shared by the HAL key/value store and the legacy host-side file, plus bounded in-memory diagnostic history.
- A versioned Hardware Abstraction Layer (HAL) contract for lifecycle, display presentation, input events, key/value storage, and optional receive-side radio tuning/status.
- A bounded storage facade over the HAL callbacks, with key validation, 4 KiB value limits, defensive read-length checks, and mock-backed tests.
- Deterministic host HAL stub and mock-based interface tests.
- Native desktop executable and host-side unit tests.
- Software frequency support for VHF 136–174 MHz and UHF 400–480 MHz; channel memories and VFO tuning are constrained to those two segments.
- No MCU assumptions, register access, physical peripheral driver, bootloader code, or firmware image.

The host program is a development harness only. It is not firmware and cannot be flashed to a radio. The HAL is an interface contract, not evidence that the RT-880 hardware is identified or supported.

## Application model boundaries

The desktop executable in `src/main_host.c` uses `wavex_radio_t` (from `radio.h`) as its radio/VFO/channel state and `wavex_menu_state_t` (from `menu.h`) for menu navigation. The separate `wavex_app_state_t` API in `app.h` / `app.c` is a small, standalone screen-navigation prototype with its own unit test; it is compiled into the core library but is not wired into the desktop host loop. It is retained as an isolated prototype, not a second authoritative copy of the host state. Its scan flag is only a software request and does not perform RF scanning. Transmission remains unavailable.

## Build and run

Requires CMake 3.16+ and a C11 compiler (for example GCC or Clang):

```sh
cmake -S rt880 -B build/rt880-host
cmake --build build/rt880-host
ctest --test-dir build/rt880-host --output-on-failure
./build/rt880-host/wavex_rt880_host
```

GitHub Actions also configures, builds, and runs the RT-880 CTest suite with both GCC and Clang on pushes and pull requests.

## Host controls

- In VFO: `u` / `d` tune the software VFO; `c` opens channel view; `m` opens the menu.
- In channel view: `n` / `p` select memories; `v` returns to VFO.
- `e` opens memory management; `l` displays diagnostics; `q` exits.
- Menu actions include VFO, channels, memory management, simulated scan, brightness, and theme.
- Brightness and theme are software settings only. Configuration is loaded from the HAL key/value store first, then from `wavex_rt880.cfg`; saves try the HAL store first and fall back to the desktop file. The host stub reports HAL storage as unsupported, so the file remains the effective persistence on desktop; neither path implies radio flash/EEPROM access.
- Diagnostics are a 64-entry RAM ring buffer, cleared at launch; they are not persistent audit storage.
- Memory manager commands: `a|Name|433.500000|12500`, `u|2|Name modifie|446.006250|12500`, `d|2`, `s|2`, `q`. Frequency is MHz (136–174 or 400–480); step is Hz; names are limited to 15 characters. The VFO stops at each segment edge and does not tune through the inter-band gap.

## HAL contract

`wavex_hal_t` carries an ABI version, structure size, capability flags, opaque context, and callbacks. Required callbacks cover start/stop, display, input, and storage. Radio tune/status callbacks are optional and must both be present when `WAVEX_HAL_CAP_RADIO_TUNE` is advertised. The host executable starts and stops the host HAL, sends each radio view to its display callback, and polls the HAL input callback before falling back to console input. The stub stores the last rendered view in RAM and returns no input events. Its storage callbacks explicitly report unsupported; the configuration layer therefore falls back to the legacy desktop file. This is a software integration test, not a physical display or keypad driver.

The storage facade (`wavex/storage.h`) is backend-neutral. It validates logical keys (ASCII letters, digits, dot, underscore and hyphen), limits values to 4096 bytes, clears read lengths on failure, and rejects a backend that reports more bytes than the supplied capacity. Its tests exercise a mock in-memory backend and confirm that the host stub's unsupported storage remains a clean failure. The configuration serializer now reads and writes the same version-1 text payload through the storage facade under key `rt880.config.v1`. The decoder validates the version, fields, channel bounds and complete payload before updating the destination structure. The desktop file parser remains available for migration/fallback, so existing `wavex_rt880.cfg` files remain readable. Tests cover a mock-backed configuration round-trip and rejection of a corrupted payload. For the host-file path, each successful save stages and validates the new payload before rotating the previous primary file to `wavex_rt880.cfg.bak`; the former `.bak` is retained as `wavex_rt880.cfg.bak.prev`. Loading tries the primary file first, then `.bak`, then `.bak.prev`, and only commits parsed values after a complete validation. The rotation is recoverable across the normal rename interruption points, but the portable C stdio implementation does not call platform-specific `fsync`/directory-sync primitives, so it does not promise persistence across sudden power loss or storage-controller cache loss.

The HAL intentionally has **no transmit, PTT, RF power, or modulation API**. Radio tuning is only an optional receive-side interface contract; the host stub does not implement it. A future target backend must be written only after the MCU, PCB revision, display controller/bus, radio IC, audio path, keypad wiring, storage, flash layout, and recovery method are confirmed.

## Host HAL integration

The host harness maps HAL input events to existing controls contextually: UP/DOWN tune the VFO on the VFO screen and navigate lists/menus elsewhere; SELECT opens the menu or activates the current menu item; BACK returns to the previous screen/menu level. The console remains available when the stub has no event. The display callback receives the current radio view plus brightness and theme on every refresh. The host stub only captures these values in RAM; it does not draw pixels. Configuration persistence tries the HAL key/value callbacks before falling back to the host file; the host stub deliberately returns unsupported for storage.

## Safety and integration policy

The RT-880 hardware is not yet identified. Do not infer pinouts, buses, registers, RF capabilities, or flash layout. Keep PTT inactive at boot in any future hardware work, default to receive-only validation, and enter a safe state on errors. Do not modify the UV-32 build files to integrate this target. Do not copy third-party firmware code unless its licence permits the intended use.
