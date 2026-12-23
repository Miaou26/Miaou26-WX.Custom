#ifndef WAVEX_RADIO_H
#define WAVEX_RADIO_H

#include "wavex/channels.h"
#include "wavex/vfo.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    WAVEX_RADIO_SCREEN_VFO = 0,
    WAVEX_RADIO_SCREEN_CHANNELS
} wavex_radio_screen_t;

typedef struct {
    wavex_vfo_t vfo;
    wavex_channels_t channels;
    wavex_radio_screen_t screen;
} wavex_radio_t;

typedef struct {
    wavex_radio_screen_t screen;
    uint32_t frequency_hz;
    uint32_t step_hz;
    size_t channel_count;
    size_t selected_channel;
    const char *channel_name;
    bool has_selected_channel;
} wavex_radio_view_t;

/* Hardware-independent application model. No tuner, storage or TX access. */
bool wavex_radio_init(wavex_radio_t *radio,
                      uint32_t minimum_hz,
                      uint32_t maximum_hz,
                      uint32_t initial_hz,
                      uint32_t step_hz);
void wavex_radio_show_screen(wavex_radio_t *radio, wavex_radio_screen_t screen);
bool wavex_radio_tune_up(wavex_radio_t *radio);
bool wavex_radio_tune_down(wavex_radio_t *radio);
bool wavex_radio_set_frequency(wavex_radio_t *radio, uint32_t frequency_hz);
bool wavex_radio_set_step(wavex_radio_t *radio, uint32_t step_hz);
bool wavex_radio_channel_add(wavex_radio_t *radio, const char *name,
                             uint32_t frequency_hz, uint32_t step_hz);
bool wavex_radio_channel_update(wavex_radio_t *radio, size_t index,
                                const char *name, uint32_t frequency_hz,
                                uint32_t step_hz);
bool wavex_radio_channel_delete(wavex_radio_t *radio, size_t index);
bool wavex_radio_channel_select(wavex_radio_t *radio, size_t index);
bool wavex_radio_channel_next(wavex_radio_t *radio);
bool wavex_radio_channel_previous(wavex_radio_t *radio);
bool wavex_radio_get_view(const wavex_radio_t *radio, wavex_radio_view_t *view);

#endif
