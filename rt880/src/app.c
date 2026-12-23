#include "wavex/app.h"

#include <stddef.h>

void wavex_app_init(wavex_app_state_t *state)
{
    if (state == NULL) {
        return;
    }

    state->screen = WAVEX_SCREEN_HOME;
    state->selected_channel = 0U;
    state->scan_requested = false;
    state->transmit_requested = false;
}

void wavex_app_handle_event(wavex_app_state_t *state, wavex_event_t event)
{
    if (state == NULL) {
        return;
    }

    switch (event) {
    case WAVEX_EVENT_NEXT:
        state->screen = (wavex_screen_t)(((unsigned int)state->screen + 1U)
                                         % (unsigned int)WAVEX_SCREEN_COUNT);
        break;

    case WAVEX_EVENT_PREVIOUS:
        state->screen = (state->screen == WAVEX_SCREEN_HOME)
                            ? (wavex_screen_t)(WAVEX_SCREEN_COUNT - 1)
                            : (wavex_screen_t)(state->screen - 1);
        break;

    case WAVEX_EVENT_SELECT:
        if (state->screen == WAVEX_SCREEN_SCAN) {
            state->scan_requested = !state->scan_requested;
        } else if (state->screen == WAVEX_SCREEN_CHANNELS) {
            if (state->selected_channel < UINT16_MAX) {
                state->selected_channel++;
            } else {
                state->selected_channel = 0U;
            }
        }
        break;

    case WAVEX_EVENT_BACK:
        state->scan_requested = false;
        state->screen = WAVEX_SCREEN_HOME;
        break;

    default:
        break;
    }

    /*
     * Transmit is intentionally not implemented in the host skeleton.
     * Keep the invariant explicit so UI events cannot request RF transmission.
     */
    state->transmit_requested = false;
}

const char *wavex_screen_name(wavex_screen_t screen)
{
    static const char *const names[WAVEX_SCREEN_COUNT] = {
        "Home", "VFO", "Channels", "Scan"
    };

    if ((unsigned int)screen >= (unsigned int)WAVEX_SCREEN_COUNT) {
        return "Unknown";
    }

    return names[screen];
}
