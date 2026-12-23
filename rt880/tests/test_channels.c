#include "wavex/channels.h"

#include <assert.h>
#include <stddef.h>

int main(void)
{
    wavex_channels_t channels;
    const wavex_channel_t *current;
    size_t i;

    wavex_channels_init(&channels);
    assert(channels.count == 0U);
    assert(wavex_channels_current(&channels) == 0);
    assert(!wavex_channels_next(&channels));
    assert(!wavex_channels_previous(&channels));

    assert(wavex_channels_add(&channels, "Local", 145500000U, 12500U));
    assert(wavex_channels_add(&channels, "Repeater", 145600000U, 12500U));
    assert(channels.count == 2U);

    current = wavex_channels_current(&channels);
    assert(current != 0);
    assert(current->frequency_hz == 145500000U);
    assert(current->step_hz == 12500U);

    assert(wavex_channels_next(&channels));
    current = wavex_channels_current(&channels);
    assert(current != 0);
    assert(current->frequency_hz == 145600000U);

    assert(wavex_channels_next(&channels));
    assert(wavex_channels_current(&channels)->frequency_hz == 145500000U);
    assert(wavex_channels_previous(&channels));
    assert(wavex_channels_current(&channels)->frequency_hz == 145600000U);

    assert(wavex_channels_select(&channels, 0U));
    assert(!wavex_channels_select(&channels, 2U));
    assert(!wavex_channels_delete(&channels, 2U));
    assert(wavex_channels_update(&channels, 0U, "Simplex",
                                 433500000U, 25000U));
    assert(wavex_channels_get(&channels, 0U)->frequency_hz == 433500000U);
    assert(wavex_channels_delete(&channels, 0U));
    assert(channels.count == 1U);
    assert(channels.selected_index == 0U);
    assert(wavex_channels_current(&channels)->frequency_hz == 145600000U);
    assert(wavex_channels_delete(&channels, 0U));
    assert(channels.count == 0U);
    assert(!wavex_channels_delete(&channels, 0U));
    assert(wavex_channels_add(&channels, "Keep", 145500000U, 12500U));
    assert(!wavex_channels_update(&channels, 0U, "", 433500000U, 25000U));
    assert(!wavex_channels_update(&channels, 0U, "Bad", 0U, 25000U));
    assert(!wavex_channels_update(&channels, 0U, "Bad", 433500000U, 0U));
    assert(!wavex_channels_add(&channels, "", 433500000U, 12500U));
    assert(!wavex_channels_add(&channels, "Bad", 433500000U, 0U));
    assert(wavex_channels_get(&channels, 2U) == 0);

    assert(!wavex_channels_add(&channels,
                               "This channel name is too long",
                               433500000U, 12500U));

    for (i = channels.count; i < WAVEX_CHANNEL_MAX_COUNT; ++i) {
        assert(wavex_channels_add(&channels, "Memory", 430000000U, 12500U));
    }
    assert(channels.count == WAVEX_CHANNEL_MAX_COUNT);
    assert(!wavex_channels_add(&channels, "Full", 430000000U, 12500U));

    wavex_channels_init(0);
    assert(!wavex_channels_add(0, "Null", 430000000U, 12500U));
    assert(!wavex_channels_select(0, 0U));
    return 0;
}
