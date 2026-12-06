#ifndef PAUSE_MENU_H
#define PAUSE_MENU_H

#include <stdint.h>

#define PAUSE_KEY_A      0x01u
#define PAUSE_KEY_B      0x02u
#define PAUSE_KEY_START  0x04u
#define PAUSE_KEY_UP     0x08u
#define PAUSE_KEY_DOWN   0x10u

typedef enum {
    PAUSE_MENU_CLOSED,
    PAUSE_MENU_OPEN,
    PAUSE_MENU_CONFIRM_MAIN
} PauseMenuState;

typedef enum {
    PAUSE_ACTION_NONE,
    PAUSE_ACTION_RESUME,
    PAUSE_ACTION_MAIN_MENU
} PauseMenuAction;

typedef struct {
    uint8_t state;
    uint8_t selection;
    uint8_t previous_keys;
    uint8_t require_release;
} PauseMenu;

void pause_menu_init(PauseMenu *menu);
void pause_menu_open(PauseMenu *menu, uint8_t held_keys);
PauseMenuAction pause_menu_tick(PauseMenu *menu, uint8_t keys);

#endif
