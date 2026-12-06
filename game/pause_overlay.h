#ifndef PAUSE_OVERLAY_H
#define PAUSE_OVERLAY_H
#include <stdint.h>
#include "banking.h"
uint8_t pause_overlay_acquire(void) USAGI_BANKED;
void pause_overlay_release(void) USAGI_BANKED;
void pause_overlay_draw(uint8_t selection) USAGI_BANKED;
void pause_overlay_message(uint8_t message) USAGI_BANKED;
#define PAUSE_MESSAGE_NONE 0u
#define PAUSE_MESSAGE_SAVED 1u
#define PAUSE_MESSAGE_SAVE_FAILED 2u
#define PAUSE_MESSAGE_NO_SAVE 3u
#define PAUSE_MESSAGE_LOAD_FAILED 4u
#define PAUSE_MESSAGE_CONFIRM_LOAD 5u
#define PAUSE_MESSAGE_COMBAT 6u
#define PAUSE_MESSAGE_DIALOGUE 7u
#define PAUSE_MESSAGE_TRANSITION 8u
#define PAUSE_MESSAGE_CAMERA 9u
#define PAUSE_MESSAGE_UNAVAILABLE 10u
#endif
