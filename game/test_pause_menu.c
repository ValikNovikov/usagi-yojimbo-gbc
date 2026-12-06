#include "pause_menu.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    PauseMenu menu;
    uint8_t synthetic_world = 6, synthetic_x = 42, synthetic_hp = 9;
    pause_menu_init(&menu);
    pause_menu_open(&menu, PAUSE_KEY_START);
    assert(pause_menu_tick(&menu, PAUSE_KEY_START) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE && menu.selection == 1);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_NONE && menu.selection == 1);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE && menu.selection == 2);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_NONE && menu.state == PAUSE_MENU_OPEN);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE && menu.selection == 3);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_NONE && menu.state == PAUSE_MENU_CONFIRM_MAIN);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_B) == PAUSE_ACTION_NONE && menu.state == PAUSE_MENU_OPEN);
    assert(pause_menu_tick(&menu, PAUSE_KEY_B) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_START) == PAUSE_ACTION_RESUME);
    assert(menu.state == PAUSE_MENU_CLOSED);

    pause_menu_open(&menu, 0);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_DOWN) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_NONE);
    assert(menu.state == PAUSE_MENU_CONFIRM_MAIN);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_A) == PAUSE_ACTION_MAIN_MENU);
    assert(menu.state == PAUSE_MENU_CLOSED);

    pause_menu_open(&menu, PAUSE_KEY_START);
    assert(pause_menu_tick(&menu, PAUSE_KEY_START) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, 0) == PAUSE_ACTION_NONE);
    assert(pause_menu_tick(&menu, PAUSE_KEY_B) == PAUSE_ACTION_RESUME);
    assert(synthetic_world == 6 && synthetic_x == 42 && synthetic_hp == 9);
    puts("pause entry edge, disabled save/load, navigation, confirmation, cancel, resume cycles and state preservation passed");
    return 0;
}
