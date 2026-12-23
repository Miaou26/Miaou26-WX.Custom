#ifndef WAVEX_RT880_MENU_H
#define WAVEX_RT880_MENU_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define WAVEX_MENU_MAX_DEPTH 4U

typedef enum {
    WAVEX_MENU_ACTION_NONE = 0,
    WAVEX_MENU_ACTION_OPEN_VFO,
    WAVEX_MENU_ACTION_OPEN_CHANNELS,
    WAVEX_MENU_ACTION_MANAGE_CHANNELS,
    WAVEX_MENU_ACTION_START_SCAN,
    WAVEX_MENU_ACTION_SET_BRIGHTNESS,
    WAVEX_MENU_ACTION_SET_THEME,
    WAVEX_MENU_ACTION_SHOW_ABOUT
} wavex_menu_action_t;

typedef struct wavex_menu_item {
    const char *label;
    const struct wavex_menu_item *children;
    size_t child_count;
    wavex_menu_action_t action;
} wavex_menu_item_t;

typedef struct {
    const wavex_menu_item_t *items[WAVEX_MENU_MAX_DEPTH];
    size_t counts[WAVEX_MENU_MAX_DEPTH];
    size_t selected[WAVEX_MENU_MAX_DEPTH];
    uint8_t depth;
    wavex_menu_action_t pending_action;
} wavex_menu_state_t;

void wavex_menu_init(wavex_menu_state_t *state,
                     const wavex_menu_item_t *root_items,
                     size_t root_count);
void wavex_menu_move(wavex_menu_state_t *state, int direction);
bool wavex_menu_select(wavex_menu_state_t *state);
bool wavex_menu_back(wavex_menu_state_t *state);
const wavex_menu_item_t *wavex_menu_current_item(const wavex_menu_state_t *state);
wavex_menu_action_t wavex_menu_take_action(wavex_menu_state_t *state);
const wavex_menu_item_t *wavex_menu_default_items(size_t *count);

#endif
