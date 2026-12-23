#ifndef WAVEX_RT880_APP_H
#define WAVEX_RT880_APP_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Standalone navigation-state prototype, retained for isolated tests.
 * The desktop host uses wavex_radio_t and wavex_menu_state_t instead;
 * this type is not the authoritative host application state.
 */
typedef enum {
    WAVEX_SCREEN_HOME = 0,
    WAVEX_SCREEN_VFO,
    WAVEX_SCREEN_CHANNELS,
    WAVEX_SCREEN_SCAN,
    WAVEX_SCREEN_COUNT
} wavex_screen_t;

typedef enum {
    WAVEX_EVENT_NEXT = 0,
    WAVEX_EVENT_PREVIOUS,
    WAVEX_EVENT_SELECT,
    WAVEX_EVENT_BACK
} wavex_event_t;

typedef struct {
    wavex_screen_t screen;
    uint16_t selected_channel;
    bool scan_requested;
    bool transmit_requested;
} wavex_app_state_t;

void wavex_app_init(wavex_app_state_t *state);
void wavex_app_handle_event(wavex_app_state_t *state, wavex_event_t event);
const char *wavex_screen_name(wavex_screen_t screen);

#ifdef __cplusplus
}
#endif

#endif
