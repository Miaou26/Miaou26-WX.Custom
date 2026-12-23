#ifndef WAVEX_RT880_HAL_H
#define WAVEX_RT880_HAL_H

/*
 * Provisional boundary only.
 *
 * No GPIO numbers, peripheral addresses, MCU types, display timings, or radio
 * commands belong here until the exact RT-880 hardware revision is identified.
 * Implementations must be supplied by a future RT-880 platform layer.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    void *context;
    bool (*display_init)(void *context);
    void (*display_clear)(void *context);
    bool (*input_read)(void *context, uint32_t *key_code);
    void (*delay_ms)(void *context, uint32_t milliseconds);
} wavex_platform_hal_t;

#endif
