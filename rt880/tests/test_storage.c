#include "wavex/storage.h"
#include "wavex/config.h"
#include "wavex/hal_host.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    bool started;
    char key[WAVEX_STORAGE_KEY_MAX_LENGTH + 1U];
    unsigned char value[WAVEX_STORAGE_VALUE_MAX_SIZE];
    size_t length;
    bool corrupt_length;
} memory_store_t;

static bool mock_start(void *opaque)
{
    ((memory_store_t *)opaque)->started = true;
    return true;
}

static void mock_stop(void *opaque)
{
    ((memory_store_t *)opaque)->started = false;
}

static bool mock_display(void *opaque, const wavex_radio_view_t *view,
                         unsigned int brightness, bool dark_theme)
{
    (void)opaque;
    (void)view;
    (void)dark_theme;
    return brightness >= 1U && brightness <= 10U;
}

static bool mock_input(void *opaque, wavex_hal_input_event_t *event)
{
    (void)opaque;
    if (event == NULL) return false;
    event->code = WAVEX_HAL_INPUT_NONE;
    return true;
}

static bool mock_read(void *opaque, const char *key, void *buffer,
                      size_t capacity, size_t *length)
{
    memory_store_t *store = opaque;
    if (!store->started || key == NULL || buffer == NULL || length == NULL ||
        strcmp(key, store->key) != 0 || store->length == 0U ||
        store->length > capacity) return false;
    memcpy(buffer, store->value, store->length);
    *length = store->corrupt_length ? capacity + 1U : store->length;
    return true;
}

static bool mock_write(void *opaque, const char *key, const void *data,
                       size_t length)
{
    memory_store_t *store = opaque;
    if (!store->started || key == NULL || data == NULL ||
        length > sizeof(store->value)) return false;
    (void)snprintf(store->key, sizeof(store->key), "%s", key);
    memcpy(store->value, data, length);
    store->length = length;
    return true;
}

int main(void)
{
    wavex_hal_t hal = {0};
    wavex_storage_t storage;
    memory_store_t memory = {0};
    wavex_hal_host_context_t host;
    wavex_hal_t host_hal;
    char output[16] = {0};
    unsigned char oversized[WAVEX_STORAGE_VALUE_MAX_SIZE];
    size_t length = 99U;
    wavex_config_t config;
    wavex_config_t loaded;

    hal.abi_version = WAVEX_HAL_ABI_VERSION;
    hal.struct_size = sizeof(hal);
    hal.context = &memory;
    hal.start = mock_start;
    hal.stop = mock_stop;
    hal.display_present = mock_display;
    hal.input_read = mock_input;
    hal.storage_read = mock_read;
    hal.storage_write = mock_write;

    assert(wavex_storage_init(&storage, &hal));
    assert(wavex_hal_start(&hal));
    assert(wavex_storage_write(&storage, "config.v1", "abc", 3U));
    assert(wavex_storage_read(&storage, "config.v1", output,
                              sizeof(output), &length));
    assert(length == 3U && memcmp(output, "abc", 3U) == 0);

    length = 99U;
    assert(!wavex_storage_read(&storage, "../config", output,
                               sizeof(output), &length));
    assert(length == 0U);
    assert(!wavex_storage_write(&storage, "bad/key", "x", 1U));
    assert(!wavex_storage_write(&storage, "empty", "x", 0U));
    assert(!wavex_storage_write(&storage, "large", output,
                                WAVEX_STORAGE_VALUE_MAX_SIZE + 1U));
    assert(!wavex_storage_read(&storage, "config.v1", output,
                               WAVEX_STORAGE_VALUE_MAX_SIZE + 1U, &length));

    wavex_config_defaults(&config);
    config.brightness = 9U;
    config.dark_theme = true;
    assert(wavex_channels_add(&config.channels, "Relais", 446006250U, 12500U));
    assert(wavex_channels_add(&config.channels, "VHF local", 145500000U, 12500U));
    assert(wavex_channels_select(&config.channels, 0U));
    assert(wavex_config_save_storage(&storage, &config));
    wavex_config_defaults(&loaded);
    assert(wavex_config_load_storage(&storage, &loaded));
    assert(loaded.brightness == 9U && loaded.dark_theme);
    assert(loaded.channels.count == 2U);
    assert(strcmp(loaded.channels.items[0].name, "Relais") == 0);
    assert(loaded.channels.items[1].frequency_hz == 145500000U);
    memory.corrupt_length = true;
    length = 99U;
    assert(!wavex_storage_read(&storage, "rt880.config.v1", oversized,
                               sizeof(oversized), &length));
    assert(length == 0U);
    memory.corrupt_length = false;

    /* Numeric fields in the serialized format must contain digits only. */
    memory.value[memory.length] = '\0';
    {
        char *brightness = strstr((char *)memory.value, "brightness=9");
        assert(brightness != NULL);
        brightness[11] = ' ';
        assert(!wavex_config_load_storage(&storage, &loaded));
        assert(loaded.brightness == 9U);
        brightness[11] = '9';
    }

    /* A truncated serialized value without its final newline is invalid. */
    --memory.length;
    assert(!wavex_config_load_storage(&storage, &loaded));
    assert(loaded.brightness == 9U);
    ++memory.length;

    memory.value[0] = 'X';
    assert(!wavex_config_load_storage(&storage, &loaded));
    assert(loaded.brightness == 9U);
    wavex_hal_stop(&hal);

    wavex_hal_host_init(&host_hal, &host);
    assert(wavex_storage_init(&storage, &host_hal));
    assert(wavex_hal_start(&host_hal));
    assert(!wavex_storage_read(&storage, "config.v1", output,
                               sizeof(output), &length));
    assert(!wavex_storage_write(&storage, "config.v1", "abc", 3U));
    wavex_hal_stop(&host_hal);

    puts("RT-880 storage abstraction tests: OK");
    return 0;
}
