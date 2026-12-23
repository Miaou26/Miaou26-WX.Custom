#ifndef WAVEX_STORAGE_H
#define WAVEX_STORAGE_H

#include "wavex/hal.h"

#include <stdbool.h>
#include <stddef.h>

#define WAVEX_STORAGE_KEY_MAX_LENGTH 32U
#define WAVEX_STORAGE_VALUE_MAX_SIZE 4096U

typedef struct {
    const wavex_hal_t *hal;
} wavex_storage_t;

/* Bind only to a validated HAL. The backend owns the actual persistence. */
bool wavex_storage_init(wavex_storage_t *storage, const wavex_hal_t *hal);
bool wavex_storage_read(const wavex_storage_t *storage, const char *key,
                        void *buffer, size_t capacity, size_t *length);
bool wavex_storage_write(const wavex_storage_t *storage, const char *key,
                         const void *data, size_t length);

#endif
