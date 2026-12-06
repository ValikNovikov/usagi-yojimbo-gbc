#ifndef USAGI_TITLE_H
#define USAGI_TITLE_H
#include <stdint.h>
#include "banking.h"
#define TITLE_PLAYING 0u
#define TITLE_SPLASH 1u
#define TITLE_MENU 2u
#define TITLE_CHOICE_NEW_GAME 0u
#define TITLE_CHOICE_CONTINUE 1u
#define TITLE_ENTRY_BOOT 0u
#define TITLE_ENTRY_RESTART 1u
#define TITLE_ENTRY_GAME_OVER 2u
extern uint8_t title_phase;
extern uint8_t title_choice;
void title_show(uint8_t phase) USAGI_BANKED;
void title_run(uint8_t entry) USAGI_BANKED;
#endif
