#include "wavex/storage.h"

#include <stdint.h>

static bool valid_key(const char *key)
{
    size_t i;

    if (key == NULL || key[0] == '\0') {
        return false;
    }
    for (i = 0U; i < WAVEX_STORAGE_KEY_MAX_LENGTH; ++i) {
        unsigned char ch = (unsigned char)key[i];
        if (ch == '\0') {
            return true;
        }
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= 'A' && ch <= 'Z') ||
              (ch >= '0' && ch <= '9') || ch == '_' || ch == '-' ||
              ch == '.')) {
            return false;
        }
    }
    return false;
}

bool wavex_storage_init(wavex_storage_t *storage, const wavex_hal_t *hal)
{
    if (storage == NULL || !wavex_hal_validate(hal)) {
        return false;
    }
    storage->hal = hal;
    return true;
}

bool wavex_storage_read(const wavex_storage_t *storage, const char *key,
                        void *buffer, size_t capacity, size_t *length)
{
    size_t actual_length = 0U;

    if (length != NULL) {
        *length = 0U;
    }
    if (storage == NULL || !wavex_hal_validate(storage->hal) ||
        !valid_key(key) || buffer == NULL || capacity == 0U ||
        capacity > WAVEX_STORAGE_VALUE_MAX_SIZE || length == NULL) {
        return false;
    }
    if (!storage->hal->storage_read(storage->hal->context, key, buffer,
                                    capacity, &actual_length) ||
        actual_length > capacity) {
        return false;
    }
    *length = actual_length;
    return true;
}

bool wavex_storage_write(const wavex_storage_t *storage, const char *key,
                         const void *data, size_t length)
{
    if (storage == NULL || !wavex_hal_validate(storage->hal) ||
        !valid_key(key) || data == NULL || length == 0U ||
        length > WAVEX_STORAGE_VALUE_MAX_SIZE) {
        return false;
    }
    return storage->hal->storage_write(storage->hal->context, key, data,
                                       length);
}
