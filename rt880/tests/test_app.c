#include "wavex/app.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    wavex_app_state_t state;

    wavex_app_init(&state);
    assert(state.screen == WAVEX_SCREEN_HOME);
    assert(state.selected_channel == 0U);
    assert(state.scan_requested == false);
    assert(state.transmit_requested == false);

    wavex_app_handle_event(&state, WAVEX_EVENT_PREVIOUS);
    assert(state.screen == WAVEX_SCREEN_SCAN);

    wavex_app_handle_event(&state, WAVEX_EVENT_SELECT);
    assert(state.scan_requested == true);

    wavex_app_handle_event(&state, WAVEX_EVENT_BACK);
    assert(state.screen == WAVEX_SCREEN_HOME);
    assert(state.scan_requested == false);

    wavex_app_handle_event(&state, WAVEX_EVENT_NEXT);
    assert(state.screen == WAVEX_SCREEN_VFO);

    wavex_app_handle_event(&state, WAVEX_EVENT_NEXT);
    assert(state.screen == WAVEX_SCREEN_CHANNELS);
    wavex_app_handle_event(&state, WAVEX_EVENT_SELECT);
    assert(state.selected_channel == 1U);

    /* No event may enable transmission in this development skeleton. */
    wavex_app_handle_event(&state, WAVEX_EVENT_SELECT);
    assert(state.transmit_requested == false);

    puts("RT-880 host state tests: OK");
    return 0;
}
