#include "wavex/menu.h"

#include <string.h>

static const wavex_menu_item_t radio_items[] = {
    {"VFO", NULL, 0U, WAVEX_MENU_ACTION_OPEN_VFO},
    {"Channels", NULL, 0U, WAVEX_MENU_ACTION_OPEN_CHANNELS},
    {"Manage memories", NULL, 0U, WAVEX_MENU_ACTION_MANAGE_CHANNELS},
    {"Scan", NULL, 0U, WAVEX_MENU_ACTION_START_SCAN}
};

static const wavex_menu_item_t display_items[] = {
    {"Brightness", NULL, 0U, WAVEX_MENU_ACTION_SET_BRIGHTNESS},
    {"Theme", NULL, 0U, WAVEX_MENU_ACTION_SET_THEME}
};

static const wavex_menu_item_t system_items[] = {
    {"About", NULL, 0U, WAVEX_MENU_ACTION_SHOW_ABOUT}
};

static const wavex_menu_item_t root_items[] = {
    {"Radio", radio_items, sizeof(radio_items) / sizeof(radio_items[0]),
     WAVEX_MENU_ACTION_NONE},
    {"Display", display_items, sizeof(display_items) / sizeof(display_items[0]),
     WAVEX_MENU_ACTION_NONE},
    {"System", system_items, sizeof(system_items) / sizeof(system_items[0]),
     WAVEX_MENU_ACTION_NONE}
};

void wavex_menu_init(wavex_menu_state_t *state,
                     const wavex_menu_item_t *items,
                     size_t count)
{
    if (state == NULL) {
        return;
    }

    (void)memset(state, 0, sizeof(*state));
    if (items == NULL || count == 0U) {
        return;
    }

    state->items[0] = items;
    state->counts[0] = count;
}

void wavex_menu_move(wavex_menu_state_t *state, int direction)
{
    size_t count;
    size_t *selected;

    if (state == NULL || state->depth >= WAVEX_MENU_MAX_DEPTH ||
        direction == 0) {
        return;
    }

    count = state->counts[state->depth];
    selected = &state->selected[state->depth];
    if (count == 0U) {
        return;
    }

    if (direction > 0) {
        *selected = (*selected + 1U) % count;
    } else {
        *selected = (*selected == 0U) ? count - 1U : *selected - 1U;
    }
}

const wavex_menu_item_t *wavex_menu_current_item(const wavex_menu_state_t *state)
{
    if (state == NULL || state->depth >= WAVEX_MENU_MAX_DEPTH ||
        state->items[state->depth] == NULL ||
        state->counts[state->depth] == 0U ||
        state->selected[state->depth] >= state->counts[state->depth]) {
        return NULL;
    }

    return &state->items[state->depth][state->selected[state->depth]];
}

bool wavex_menu_select(wavex_menu_state_t *state)
{
    const wavex_menu_item_t *item;

    if (state == NULL) {
        return false;
    }

    item = wavex_menu_current_item(state);
    if (item == NULL) {
        return false;
    }

    if (item->children != NULL && item->child_count > 0U) {
        if ((unsigned int)state->depth + 1U >= WAVEX_MENU_MAX_DEPTH) {
            return false;
        }
        state->depth++;
        state->items[state->depth] = item->children;
        state->counts[state->depth] = item->child_count;
        state->selected[state->depth] = 0U;
        return false;
    }

    state->pending_action = item->action;
    return item->action != WAVEX_MENU_ACTION_NONE;
}

bool wavex_menu_back(wavex_menu_state_t *state)
{
    if (state == NULL || state->depth == 0U) {
        return false;
    }

    state->items[state->depth] = NULL;
    state->counts[state->depth] = 0U;
    state->selected[state->depth] = 0U;
    state->depth--;
    return true;
}

wavex_menu_action_t wavex_menu_take_action(wavex_menu_state_t *state)
{
    wavex_menu_action_t action;

    if (state == NULL) {
        return WAVEX_MENU_ACTION_NONE;
    }

    action = state->pending_action;
    state->pending_action = WAVEX_MENU_ACTION_NONE;
    return action;
}

const wavex_menu_item_t *wavex_menu_default_items(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(root_items) / sizeof(root_items[0]);
    }
    return root_items;
}
