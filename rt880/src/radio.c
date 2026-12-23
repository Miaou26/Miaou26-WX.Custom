#include "wavex/radio.h"
#include "wavex/bands.h"

void wavex_radio_show_screen(wavex_radio_t *radio, wavex_radio_screen_t screen)
{
    if (radio != 0 &&
        (screen == WAVEX_RADIO_SCREEN_VFO ||
         screen == WAVEX_RADIO_SCREEN_CHANNELS)) {
        radio->screen = screen;
    }
}

bool wavex_radio_init(wavex_radio_t *radio,
                      uint32_t minimum_hz,
                      uint32_t maximum_hz,
                      uint32_t initial_hz,
                      uint32_t step_hz)
{
    if (radio == 0 || !wavex_frequency_is_supported(initial_hz) ||
        !wavex_vfo_init(&radio->vfo, minimum_hz, maximum_hz,
                        initial_hz, step_hz)) {
        return false;
    }

    wavex_channels_init(&radio->channels);
    radio->screen = WAVEX_RADIO_SCREEN_VFO;
    return true;
}

static uint32_t current_band_minimum(uint32_t frequency_hz)
{
    return frequency_hz <= WAVEX_VHF_MAX_FREQUENCY_HZ
               ? WAVEX_VHF_MIN_FREQUENCY_HZ
               : WAVEX_UHF_MIN_FREQUENCY_HZ;
}

static uint32_t current_band_maximum(uint32_t frequency_hz)
{
    return frequency_hz <= WAVEX_VHF_MAX_FREQUENCY_HZ
               ? WAVEX_VHF_MAX_FREQUENCY_HZ
               : WAVEX_UHF_MAX_FREQUENCY_HZ;
}

bool wavex_radio_tune_up(wavex_radio_t *radio)
{
    uint32_t maximum;

    if (radio == 0 || !wavex_frequency_is_supported(radio->vfo.frequency_hz)) {
        return false;
    }
    maximum = current_band_maximum(radio->vfo.frequency_hz);
    if (radio->vfo.frequency_hz > maximum ||
        radio->vfo.step_hz > maximum - radio->vfo.frequency_hz) {
        return false;
    }
    return wavex_vfo_step_up(&radio->vfo);
}

bool wavex_radio_tune_down(wavex_radio_t *radio)
{
    uint32_t minimum;

    if (radio == 0 || !wavex_frequency_is_supported(radio->vfo.frequency_hz)) {
        return false;
    }
    minimum = current_band_minimum(radio->vfo.frequency_hz);
    if (radio->vfo.frequency_hz < minimum ||
        radio->vfo.step_hz > radio->vfo.frequency_hz - minimum) {
        return false;
    }
    return wavex_vfo_step_down(&radio->vfo);
}

bool wavex_radio_set_frequency(wavex_radio_t *radio, uint32_t frequency_hz)
{
    return radio != 0 && wavex_frequency_is_supported(frequency_hz) &&
           wavex_vfo_set_frequency(&radio->vfo, frequency_hz);
}

bool wavex_radio_set_step(wavex_radio_t *radio, uint32_t step_hz)
{
    return radio != 0 && wavex_vfo_set_step(&radio->vfo, step_hz);
}

static bool channel_frequency_valid(const wavex_radio_t *radio,
                                    uint32_t frequency_hz)
{
    return radio != 0 &&
           frequency_hz >= radio->vfo.minimum_hz &&
           frequency_hz <= radio->vfo.maximum_hz &&
           wavex_frequency_is_supported(frequency_hz);
}

bool wavex_radio_channel_add(wavex_radio_t *radio, const char *name,
                             uint32_t frequency_hz, uint32_t step_hz)
{
    if (!channel_frequency_valid(radio, frequency_hz)) {
        return false;
    }
    return wavex_channels_add(&radio->channels, name, frequency_hz, step_hz);
}

bool wavex_radio_channel_update(wavex_radio_t *radio, size_t index,
                                const char *name, uint32_t frequency_hz,
                                uint32_t step_hz)
{
    if (!channel_frequency_valid(radio, frequency_hz) ||
        !wavex_channels_update(&radio->channels, index, name,
                               frequency_hz, step_hz)) {
        return false;
    }

    if (radio->channels.selected_index == index) {
        (void)wavex_vfo_set_frequency(&radio->vfo, frequency_hz);
        (void)wavex_vfo_set_step(&radio->vfo, step_hz);
    }
    return true;
}

bool wavex_radio_channel_delete(wavex_radio_t *radio, size_t index)
{
    size_t previous_selected;

    if (radio == 0 || index >= radio->channels.count) {
        return false;
    }

    previous_selected = radio->channels.selected_index;
    if (!wavex_channels_delete(&radio->channels, index)) {
        return false;
    }

    if (radio->channels.count > 0U &&
        (index == previous_selected || index < previous_selected)) {
        const wavex_channel_t *channel =
            wavex_channels_current(&radio->channels);
        if (channel != 0) {
            (void)wavex_vfo_set_frequency(&radio->vfo, channel->frequency_hz);
            (void)wavex_vfo_set_step(&radio->vfo, channel->step_hz);
        }
    }
    return true;
}

bool wavex_radio_channel_select(wavex_radio_t *radio, size_t index)
{
    const wavex_channel_t *channel;

    if (radio == 0 || !wavex_channels_select(&radio->channels, index)) {
        return false;
    }
    channel = wavex_channels_current(&radio->channels);
    if (channel == 0) {
        return false;
    }
    (void)wavex_vfo_set_frequency(&radio->vfo, channel->frequency_hz);
    (void)wavex_vfo_set_step(&radio->vfo, channel->step_hz);
    return true;
}

bool wavex_radio_channel_next(wavex_radio_t *radio)
{
    if (radio == 0 || !wavex_channels_next(&radio->channels)) {
        return false;
    }
    return wavex_radio_channel_select(radio, radio->channels.selected_index);
}

bool wavex_radio_channel_previous(wavex_radio_t *radio)
{
    if (radio == 0 || !wavex_channels_previous(&radio->channels)) {
        return false;
    }
    return wavex_radio_channel_select(radio, radio->channels.selected_index);
}

bool wavex_radio_get_view(const wavex_radio_t *radio, wavex_radio_view_t *view)
{
    const wavex_channel_t *channel;

    if (radio == 0 || view == 0) {
        return false;
    }

    channel = wavex_channels_current(&radio->channels);
    view->screen = radio->screen;
    view->frequency_hz = radio->vfo.frequency_hz;
    view->step_hz = radio->vfo.step_hz;
    view->channel_count = radio->channels.count;
    view->selected_channel = radio->channels.selected_index;
    view->has_selected_channel = channel != 0;
    view->channel_name = channel != 0 ? channel->name : 0;
    return true;
}
