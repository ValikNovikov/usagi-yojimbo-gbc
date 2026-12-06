#ifndef ACTOR_SPAWN_H
#define ACTOR_SPAWN_H
#include "battle.h"
#include "banking.h"
/* Original $5436, player slot is reserved by the GBC control adapter. Returns 1..3 or 0 if full. */
uint8_t actor_spawn(Battle *b,uint8_t type,uint8_t spawn_x,uint8_t target_offset,uint16_t camera) USAGI_BANKED;
void actor_seed_random(Battle *b) USAGI_BANKED;
#endif
