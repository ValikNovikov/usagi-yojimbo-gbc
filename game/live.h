#ifndef LIVE_H
#define LIVE_H
#include <stdint.h>
void live_begin(void);
void live_end(void);
uint8_t live_tick(uint16_t player,uint8_t camera,uint8_t player_offset);
#endif
