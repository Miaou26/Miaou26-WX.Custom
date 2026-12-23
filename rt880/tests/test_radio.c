#include "wavex/radio.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    wavex_radio_t radio;
    wavex_radio_view_t view;

    assert(wavex_radio_init(&radio, 136000000U, 480000000U,
                            430000000U, 12500U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.screen == WAVEX_RADIO_SCREEN_VFO);
    assert(view.frequency_hz == 430000000U);
    assert(!view.has_selected_channel);

    assert(wavex_radio_channel_add(&radio, "Canal 1",
                                   433500000U, 12500U));
    assert(wavex_radio_channel_add(&radio, "Canal 2",
                                   446006250U, 6250U));
    assert(!wavex_radio_channel_add(&radio, "Hors bande",
                                    399999999U, 12500U));
    assert(wavex_radio_channel_select(&radio, 0U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.has_selected_channel);
    assert(strcmp(view.channel_name, "Canal 1") == 0);
    assert(view.frequency_hz == 433500000U);

    assert(wavex_radio_channel_next(&radio));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.selected_channel == 1U);
    assert(view.frequency_hz == 446006250U);
    assert(view.step_hz == 6250U);

    assert(wavex_radio_channel_next(&radio));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.selected_channel == 0U);
    assert(view.frequency_hz == 433500000U);

    assert(wavex_radio_channel_previous(&radio));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.selected_channel == 1U);

    assert(wavex_radio_channel_update(&radio, 1U, "Canal modifie",
                                      446012500U, 12500U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.frequency_hz == 446012500U);
    assert(view.step_hz == 12500U);
    assert(strcmp(view.channel_name, "Canal modifie") == 0);
    assert(!wavex_radio_channel_update(&radio, 1U, "Invalide",
                                       500000000U, 12500U));

    wavex_radio_show_screen(&radio, WAVEX_RADIO_SCREEN_CHANNELS);
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.screen == WAVEX_RADIO_SCREEN_CHANNELS);
    assert(wavex_radio_tune_up(&radio));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.frequency_hz == 446025000U);

    assert(wavex_radio_channel_delete(&radio, 1U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.channel_count == 1U);
    assert(view.selected_channel == 0U);
    assert(view.frequency_hz == 433500000U);
    assert(!wavex_radio_channel_delete(&radio, 1U));
    assert(wavex_radio_channel_delete(&radio, 0U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.channel_count == 0U);
    assert(!view.has_selected_channel);

    assert(wavex_radio_channel_add(&radio, "VHF",
                                   145500000U, 12500U));
    assert(!wavex_radio_channel_add(&radio, "Inter-bande",
                                    200000000U, 12500U));
    assert(!wavex_radio_set_frequency(&radio, 200000000U));
    assert(wavex_radio_channel_select(&radio, 0U));
    assert(wavex_radio_get_view(&radio, &view));
    assert(view.frequency_hz == 145500000U);
    radio.vfo.frequency_hz = 173999000U;
    assert(!wavex_radio_tune_up(&radio));
    assert(radio.vfo.frequency_hz == 173999000U);
    assert(wavex_radio_set_frequency(&radio, 433500000U));

    puts("RT-880 radio integration tests: OK");
    return 0;
}
