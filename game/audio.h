#ifndef USAGI_AUDIO_H
#define USAGI_AUDIO_H
#include <stdint.h>
#include "banking.h"
void audio_reset(void) USAGI_BANKED;
void audio_request(uint8_t id) USAGI_BANKED;
void audio_service(void) USAGI_BANKED;
#endif
