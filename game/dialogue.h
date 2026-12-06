#ifndef DIALOGUE_H
#define DIALOGUE_H
#include <stdint.h>
#include "banking.h"
typedef struct {uint16_t cursor; uint8_t cooldown;} Dialogue;
/* Selector high bit bypasses cooldown, as at $605a. */
uint8_t dialogue_begin(Dialogue *d,uint8_t selector) USAGI_BANKED;
/* Returns original dictionary word length, 0 at end. alt selects optional synonym. */
uint8_t dialogue_next(Dialogue *d,uint8_t alt,char out[16]) USAGI_BANKED;
uint8_t player_normalize(uint8_t active_low_port1,uint8_t active_low_port2,uint8_t facing) USAGI_BANKED;
#endif
