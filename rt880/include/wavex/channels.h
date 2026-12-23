#ifndef WAVEX_CHANNELS_H
#define WAVEX_CHANNELS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WAVEX_CHANNEL_MAX_COUNT 32U
#define WAVEX_CHANNEL_NAME_LENGTH 16U

typedef struct {
    char name[WAVEX_CHANNEL_NAME_LENGTH];
    uint32_t frequency_hz;
    uint32_t step_hz;
} wavex_channel_t;

typedef struct {
    wavex_channel_t items[WAVEX_CHANNEL_MAX_COUNT];
    size_t count;
    size_t selected_index;
} wavex_channels_t;

void wavex_channels_init(wavex_channels_t *channels);
bool wavex_channels_add(wavex_channels_t *channels,
                        const char *name,
                        uint32_t frequency_hz,
                        uint32_t step_hz);
bool wavex_channels_update(wavex_channels_t *channels,
                           size_t index,
                           const char *name,
                           uint32_t frequency_hz,
                           uint32_t step_hz);
bool wavex_channels_delete(wavex_channels_t *channels, size_t index);
bool wavex_channels_select(wavex_channels_t *channels, size_t index);
bool wavex_channels_next(wavex_channels_t *channels);
bool wavex_channels_previous(wavex_channels_t *channels);
const wavex_channel_t *wavex_channels_get(const wavex_channels_t *channels,
                                          size_t index);
const wavex_channel_t *wavex_channels_current(const wavex_channels_t *channels);

#endif
