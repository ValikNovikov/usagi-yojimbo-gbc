#ifndef USAGI_REPLAY_H
#define USAGI_REPLAY_H
#include <stdint.h>
#include "stats.h"
void replay_begin(uint8_t kind);
uint8_t replay_tick(Stats *stats);
void replay_end(void);
#endif
