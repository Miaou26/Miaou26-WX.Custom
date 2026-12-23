#include "wavex/app.h"

#include <stdio.h>

static void print_state(const wavex_app_state_t *state)
{
    printf("\nWaveX RT-880 host harness\n");
    printf("Screen: %s\n", wavex_screen_name(state->screen));
    printf("Channel cursor: %u\n", (unsigned int)state->selected_channel);
    printf("Scan requested: %s\n", state->scan_requested ? "yes" : "no");
    printf("Transmit requested: %s (intentionally disabled)\n",
           state->transmit_requested ? "yes" : "no");
    printf("Keys: n=next, p=previous, s=select, b=back, q=quit\n");
}

int main(void)
{
    wavex_app_state_t state;
    int character;

    wavex_app_init(&state);
    print_state(&state);

    while ((character = getchar()) != EOF) {
        wavex_event_t event;

        switch (character) {
        case 'n':
            event = WAVEX_EVENT_NEXT;
            break;
        case 'p':
            event = WAVEX_EVENT_PREVIOUS;
            break;
        case 's':
            event = WAVEX_EVENT_SELECT;
            break;
        case 'b':
            event = WAVEX_EVENT_BACK;
            break;
        case 'q':
            return 0;
        case '\n':
        case '\r':
            continue;
        default:
            continue;
        }

        wavex_app_handle_event(&state, event);
        print_state(&state);
    }

    return 0;
}
