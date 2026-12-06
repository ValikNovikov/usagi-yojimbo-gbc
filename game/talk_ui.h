#ifndef TALK_UI_H
#define TALK_UI_H
#include <stdint.h>
#include "banking.h"
void talk_init(void) USAGI_BANKED;
void talk_invalidate(void) USAGI_BANKED;
#define TALK_PASSIVE_TICKS 88u
void talk_open(uint8_t selector,uint8_t duration) USAGI_BANKED;
uint8_t talk_tick(void) USAGI_BANKED;
void talk_close(void) USAGI_BANKED;
void talk_ending(void) USAGI_BANKED;
void talk_game_over(void) USAGI_BANKED;
#endif
