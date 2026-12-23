#ifndef WAVEX_HAL_HOST_H
#define WAVEX_HAL_HOST_H
#include "wavex/hal.h"
typedef struct {
 bool started; bool has_last_view; wavex_radio_view_t last_view;
 unsigned int last_brightness; bool last_dark_theme;
} wavex_hal_host_context_t;
/* Deterministic stub: no physical display, keypad, storage or RF access. */
void wavex_hal_host_init(wavex_hal_t *hal, wavex_hal_host_context_t *context);
#endif
