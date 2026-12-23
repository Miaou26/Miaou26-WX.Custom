#include "wavex/channels.h"

static bool copy_name(char destination[WAVEX_CHANNEL_NAME_LENGTH],
                      const char *source)
{
    size_t i;

    if (source == 0 || source[0] == '\0') {
        return false;
    }

    for (i = 0U; i < WAVEX_CHANNEL_NAME_LENGTH; ++i) {
        destination[i] = source[i];
        if (source[i] == '\0') {
            return true;
        }
    }

    destination[WAVEX_CHANNEL_NAME_LENGTH - 1U] = '\0';
    return false;
}

void wavex_channels_init(wavex_channels_t *channels)
{
    size_t i;

    if (channels == 0) {
        return;
    }

    channels->count = 0U;
    channels->selected_index = 0U;
    for (i = 0U; i < WAVEX_CHANNEL_MAX_COUNT; ++i) {
        channels->items[i].name[0] = '\0';
        channels->items[i].frequency_hz = 0U;
        channels->items[i].step_hz = 0U;
    }
}

bool wavex_channels_add(wavex_channels_t *channels,
                        const char *name,
                        uint32_t frequency_hz,
                        uint32_t step_hz)
{
    wavex_channel_t entry;

    if (channels == 0 || channels->count >= WAVEX_CHANNEL_MAX_COUNT ||
        frequency_hz == 0U || step_hz == 0U ||
        !copy_name(entry.name, name)) {
        return false;
    }

    entry.frequency_hz = frequency_hz;
    entry.step_hz = step_hz;
    channels->items[channels->count] = entry;
    ++channels->count;
    return true;
}

bool wavex_channels_update(wavex_channels_t *channels,
                           size_t index,
                           const char *name,
                           uint32_t frequency_hz,
                           uint32_t step_hz)
{
    wavex_channel_t entry;

    if (channels == 0 || index >= channels->count ||
        frequency_hz == 0U || step_hz == 0U ||
        !copy_name(entry.name, name)) {
        return false;
    }

    entry.frequency_hz = frequency_hz;
    entry.step_hz = step_hz;
    channels->items[index] = entry;
    return true;
}

bool wavex_channels_delete(wavex_channels_t *channels, size_t index)
{
    size_t i;

    if (channels == 0 || index >= channels->count) {
        return false;
    }

    for (i = index; i + 1U < channels->count; ++i) {
        channels->items[i] = channels->items[i + 1U];
    }
    --channels->count;
    channels->items[channels->count].name[0] = '\0';
    channels->items[channels->count].frequency_hz = 0U;
    channels->items[channels->count].step_hz = 0U;

    if (channels->count == 0U) {
        channels->selected_index = 0U;
    } else if (index < channels->selected_index) {
        --channels->selected_index;
    } else if (index == channels->selected_index &&
               channels->selected_index >= channels->count) {
        channels->selected_index = channels->count - 1U;
    }
    return true;
}

bool wavex_channels_select(wavex_channels_t *channels, size_t index)
{
    if (channels == 0 || index >= channels->count) {
        return false;
    }

    channels->selected_index = index;
    return true;
}

bool wavex_channels_next(wavex_channels_t *channels)
{
    if (channels == 0 || channels->count == 0U) {
        return false;
    }

    channels->selected_index =
        (channels->selected_index + 1U) % channels->count;
    return true;
}

bool wavex_channels_previous(wavex_channels_t *channels)
{
    if (channels == 0 || channels->count == 0U) {
        return false;
    }

    if (channels->selected_index == 0U) {
        channels->selected_index = channels->count - 1U;
    } else {
        --channels->selected_index;
    }
    return true;
}

const wavex_channel_t *wavex_channels_get(const wavex_channels_t *channels,
                                          size_t index)
{
    if (channels == 0 || index >= channels->count) {
        return 0;
    }

    return &channels->items[index];
}

const wavex_channel_t *wavex_channels_current(const wavex_channels_t *channels)
{
    if (channels == 0) {
        return 0;
    }

    return wavex_channels_get(channels, channels->selected_index);
}
