#include "wavex/menu.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    wavex_menu_state_t menu;
    size_t root_count = 0U;
    const wavex_menu_item_t *root = wavex_menu_default_items(&root_count);
    const wavex_menu_item_t *current;

    assert(root != NULL);
    assert(root_count == 3U);
    wavex_menu_init(&menu, root, root_count);

    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->label[0] == 'R');

    /* Enter Radio, select memory management, then Scan. */
    assert(wavex_menu_select(&menu) == false);
    assert(menu.depth == 1U);
    wavex_menu_move(&menu, 1);
    wavex_menu_move(&menu, 1);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->action == WAVEX_MENU_ACTION_MANAGE_CHANNELS);
    assert(wavex_menu_select(&menu) == true);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_MANAGE_CHANNELS);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_NONE);

    wavex_menu_move(&menu, 1);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->action == WAVEX_MENU_ACTION_START_SCAN);
    assert(wavex_menu_select(&menu) == true);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_START_SCAN);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_NONE);

    assert(wavex_menu_back(&menu) == true);
    assert(menu.depth == 0U);
    assert(wavex_menu_back(&menu) == false);

    /* Display submenu exposes brightness and theme actions. */
    wavex_menu_move(&menu, 1);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->label[0] == 'D');
    assert(wavex_menu_select(&menu) == false);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->action == WAVEX_MENU_ACTION_SET_BRIGHTNESS);
    assert(wavex_menu_select(&menu) == true);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_SET_BRIGHTNESS);
    wavex_menu_move(&menu, 1);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->action == WAVEX_MENU_ACTION_SET_THEME);
    assert(wavex_menu_select(&menu) == true);
    assert(wavex_menu_take_action(&menu) == WAVEX_MENU_ACTION_SET_THEME);
    assert(wavex_menu_back(&menu) == true);
    assert(menu.depth == 0U);

    wavex_menu_move(&menu, -1);
    /* Up from the first item wraps to the last root item. */
    wavex_menu_move(&menu, -1);
    current = wavex_menu_current_item(&menu);
    assert(current != NULL);
    assert(current->label[0] == 'S');

    puts("RT-880 menu tests: OK");
    return 0;
}
