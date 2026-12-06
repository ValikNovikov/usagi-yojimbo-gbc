#include "pause_menu.h"

#define OPTION_RESUME 0u
#define OPTION_SAVE 1u
#define OPTION_LOAD 2u
#define OPTION_MAIN 3u

void pause_menu_init(PauseMenu *menu) {
    menu->state = PAUSE_MENU_CLOSED;
    menu->selection = OPTION_RESUME;
    menu->previous_keys = 0;
    menu->require_release = 1;
}

void pause_menu_open(PauseMenu *menu, uint8_t held_keys) {
    menu->state = PAUSE_MENU_OPEN;
    menu->selection = OPTION_RESUME;
    menu->previous_keys = held_keys;
    menu->require_release = 1;
}

PauseMenuAction pause_menu_tick(PauseMenu *menu, uint8_t keys) {
    uint8_t pressed;
    if (menu->state == PAUSE_MENU_CLOSED) return PAUSE_ACTION_NONE;
    if (menu->require_release) {
        menu->previous_keys = keys;
        if (!keys) menu->require_release = 0;
        return PAUSE_ACTION_NONE;
    }
    pressed = keys & (uint8_t)~menu->previous_keys;
    menu->previous_keys = keys;
    if (menu->state == PAUSE_MENU_CONFIRM_MAIN) {
        if (pressed & (PAUSE_KEY_B | PAUSE_KEY_START)) {
            menu->state = PAUSE_MENU_OPEN;
            menu->require_release = 1;
        } else if (pressed & PAUSE_KEY_A) {
            menu->state = PAUSE_MENU_CLOSED;
            menu->require_release = 1;
            return PAUSE_ACTION_MAIN_MENU;
        }
        return PAUSE_ACTION_NONE;
    }
    if (pressed & (PAUSE_KEY_B | PAUSE_KEY_START)) {
        menu->state = PAUSE_MENU_CLOSED;
        menu->require_release = 1;
        return PAUSE_ACTION_RESUME;
    }
    if (pressed & PAUSE_KEY_UP) menu->selection = (menu->selection + 3u) & 3u;
    if (pressed & PAUSE_KEY_DOWN) menu->selection = (menu->selection + 1u) & 3u;
    if ((pressed & PAUSE_KEY_A) && menu->selection == OPTION_RESUME) {
        menu->state = PAUSE_MENU_CLOSED;
        menu->require_release = 1;
        return PAUSE_ACTION_RESUME;
    }
    if ((pressed & PAUSE_KEY_A) && menu->selection == OPTION_MAIN) {
        menu->state = PAUSE_MENU_CONFIRM_MAIN;
        menu->require_release = 1;
    }
    /* SAVE and LOAD remain visible but intentionally disabled. */
    return PAUSE_ACTION_NONE;
}
