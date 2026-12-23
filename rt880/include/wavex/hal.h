#ifndef WAVEX_HAL_H
#define WAVEX_HAL_H
#include "wavex/radio.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define WAVEX_HAL_ABI_VERSION 1U
#define WAVEX_HAL_CAP_RADIO_TUNE (1UL << 0)
typedef enum { WAVEX_HAL_INPUT_NONE=0, WAVEX_HAL_INPUT_UP, WAVEX_HAL_INPUT_DOWN, WAVEX_HAL_INPUT_SELECT, WAVEX_HAL_INPUT_BACK } wavex_hal_input_code_t;
typedef struct { wavex_hal_input_code_t code; } wavex_hal_input_event_t;
typedef struct { uint32_t frequency_hz; bool available; } wavex_hal_radio_status_t;
typedef struct wavex_hal {
 uint32_t abi_version; size_t struct_size; uint32_t capabilities; void *context;
 bool (*start)(void *); void (*stop)(void *);
 bool (*display_present)(void *, const wavex_radio_view_t *, unsigned int, bool);
 bool (*input_read)(void *, wavex_hal_input_event_t *);
 bool (*storage_read)(void *, const char *, void *, size_t, size_t *);
 bool (*storage_write)(void *, const char *, const void *, size_t);
 /* Receive-side tune/status only. There is deliberately no transmit/PTT API. */
 bool (*radio_tune)(void *, uint32_t);
 bool (*radio_get_status)(void *, wavex_hal_radio_status_t *);
} wavex_hal_t;
bool wavex_hal_validate(const wavex_hal_t *hal);
bool wavex_hal_start(const wavex_hal_t *hal);
void wavex_hal_stop(const wavex_hal_t *hal);
#endif
