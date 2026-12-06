#ifndef USAGI_CHECKPOINT_SRAM_H
#define USAGI_CHECKPOINT_SRAM_H
#include <stdint.h>
#include "banking.h"
#include "save_checkpoint.h"

uint8_t checkpoint_available(void) USAGI_BANKED;
uint8_t checkpoint_load(SaveCheckpoint *out) USAGI_BANKED;
uint8_t checkpoint_store(const SaveCheckpoint *save) USAGI_BANKED;

#endif
