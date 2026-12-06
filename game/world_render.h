#ifndef USAGI_WORLD_RENDER_H
#define USAGI_WORLD_RENDER_H
#include <stdint.h>
#include "banking.h"
void world_render_init(uint16_t camera) USAGI_BANKED;
uint8_t world_render_tick(uint16_t camera) USAGI_BANKED;
#endif
